"""Offline Windows application and file-only command line entry point."""
from pathlib import Path
import argparse
import json
import queue
import time
import subprocess
import sys
import threading
import tkinter as tk
from tkinter import filedialog,messagebox,ttk

from builder_core import BuildError,build_firmware,OUTPUT_NAME,OUTPUT_SHA256

# Change only after KÃ¡ri has accepted this exact firmware on hardware.
import os
import tempfile
from builder_core import FEATURES, selection_mask, resource_root, checked_resources

TOOLS = {
    'smart': ('SmartSlice','Detect hits and set slice points in CREATE SLICE GRID.', 'smartslice-03-smart'),
    'lab': ('SampleLAB','Chop and trim a new recording or a sample from the +Drive. Save to the +Drive or add to the sample pool.', 'lab-selected'),
    'zoom': ('Universal Waveform Zoom','Zoom and pan SRC waveforms. Use G on SLICE.', 'zoom-02-detail-64x'),
    'cfade': ('CFADE','Smooth the loop point when a SLICE repeats.', 'cfade-02-value-30')
}

def settings_file():
    base = Path(os.getenv('LOCALAPPDATA') or Path.home()) if os.name=='nt' else Path.home()/'Library/Application Support'
    return base/'DT2 Sample Editing'/'selection.json'

def previous(path):
    try:
        value=json.loads(path.read_text(encoding='utf-8'))
        if isinstance(value,list):
            selection_mask(value)
            return tuple(value)
    except (OSError,ValueError,BuildError,TypeError):
        pass
    return FEATURES

def remember(path,features):
    selection_mask(features)
    path.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:
        tmp=Path(f.name)
    try:
        tmp.write_text(json.dumps(features),encoding='utf-8')
        os.replace(tmp,path)
    finally:
        tmp.unlink(missing_ok=True)

class Application:
    def __init__(self,root,prefs=None):
        self.root=root
        self.prefs=prefs or settings_file()
        resources,_=checked_resources()
        brand=resources/'assets/brand'
        if os.name=='nt':
            root.iconbitmap(default=str(brand/'digitakt-modular.ico'))
        self.header_icon=tk.PhotoImage(master=root,file=str(brand/'digitakt-modular-32.png'))
        root.title('Digitakt II  /  Sample Editing Pack')
        self.stock=tk.StringVar()
        self.output=tk.StringVar()
        self.events=queue.Queue()
        self.busy=False
        self.auto=''
        self.controls=[]
        self.flags={}
        self.cards={}
        self.images=[]
        self.checks=[]
        bg='#101722'
        ink='#f5f8fe'
        muted='#b5c4d7'
        mint='#64edc5'
        face='Segoe UI' if os.name=='nt' else 'Helvetica Neue'
        def label(parent,text,size=14,color=ink,bold=False,**kw):
            return tk.Label(parent,text=text,fg=color,bg=parent['bg'],bd=0,padx=0,pady=0,
                            font=(face,-size,'bold' if bold else 'normal'),**kw)
        box=tk.Frame(root,bg=bg,padx=22,pady=16)
        box.pack(fill='both',expand=True)
        header=tk.Frame(box,bg=bg)
        header.pack(fill='x')
        label(header,'',image=self.header_icon).pack(side='left',padx=(0,10))
        label(header,'Sample Editing Pack',26,bold=True).pack(side='left')
        label(header,'DIGITAKT II     /     OS 1.17',13,mint,True).pack(side='right')
        label(box,'Start with the original OS every time. Your last successful selection is saved on this computer.',14,muted).pack(anchor='w',pady=(3,15))
        grid=tk.Frame(box,bg=bg)
        grid.pack(fill='x')
        saved=previous(self.prefs)
        scale=2 if root.winfo_screenwidth()>=1200 and root.winfo_screenheight()>=710 else 1
        width=256 if scale==2 else 211
        for i,(key,(title,desc,img)) in enumerate(TOOLS.items()):
            card=tk.Frame(grid,bg='#1b2737',padx=9,pady=10,highlightthickness=1)
            card.grid(row=0,column=i,padx=(0 if not i else 8,0),sticky='nsew')
            grid.columnconfigure(i,weight=1,uniform='cards')
            self.cards[key]=card
            flag=self.flags[key]=tk.BooleanVar(value=key in saved)
            check=tk.Checkbutton(card,text=title,variable=flag,command=self.refresh,
                font=(face,-15 if scale==2 else -14,'bold'),fg=ink,bg=card['bg'],activebackground=card['bg'],
                activeforeground=mint,selectcolor='#0f1722',highlightthickness=0,bd=0,padx=1)
            check.pack(anchor='w',pady=(0,9))
            self.controls.append(check)
            self.checks.append(check)
            image=tk.PhotoImage(file=str(resource_root()/'assets'/(img+'.png'))).zoom(scale)
            self.images.append(image)
            preview=label(card,'',image=image,cursor='hand2')
            preview.pack()
            caption=label(card,desc,14,muted,wraplength=width,justify='left',anchor='nw',cursor='hand2')
            caption.pack(fill='x',pady=(9,0))
            for widget in (preview,caption):
                widget.bind('<Button-1>',lambda e,c=check:c.invoke())
        self.summary=label(box,'',15,mint,True)
        self.summary.pack(anchor='w',pady=(13,8))
        for title,var,command in [('Original OS 1.17',self.stock,self.choose_stock),('New firmware',self.output,self.choose_output)]:
            row=tk.Frame(box,bg=bg)
            row.pack(fill='x',pady=3)
            field=label(row,title,14,width=17,anchor='w')
            field.pack(side='left')
            if var is self.output:self.output_label=field
            entry=ttk.Entry(row,textvariable=var,font=(face,-14))
            entry.pack(side='left',fill='x',expand=True,ipady=3)
            button=ttk.Button(row,text='Browse…',command=command)
            button.pack(side='left',padx=(8,0))
            self.controls.extend([entry,button])
        action=tk.Frame(box,bg=bg)
        action.pack(fill='x',pady=(10,8))
        self.build_button=tk.Button(action,text='Build firmware',command=self.start,bg=mint,fg=bg,
            activebackground='#afffe7',font=(face,-15,'bold'),bd=0,padx=18,pady=7)
        self.build_button.pack(side='left')
        self.controls.append(self.build_button)
        self.saved=None
        self.step=0
        self.reveal=ttk.Button(action,text='Show in Finder' if sys.platform=='darwin' else 'Show in Explorer',
                               command=self.show_file,state='disabled')
        self.reveal.pack(side='right')
        self.elapsed=label(action,'',14,muted,True,width=9)
        self.elapsed.pack(side='right',padx=8)
        self.status=label(action,'Choose your original OS 1.17 file',16,ink,True,anchor='w')
        self.status.pack(side='left',padx=16,fill='x',expand=True)
        self.track=tk.Canvas(box,height=7,bg='#344459',bd=0,highlightthickness=0)
        self.track.pack(fill='x',pady=(1,6))
        self.track.bind('<Configure>',lambda e:self.paint())
        self.log=tk.Text(box,height=3,wrap='word',state='disabled',font=(face,-14),bg=bg,fg=ink,bd=0,highlightthickness=0,width=60)
        self.log.pack(fill='x',pady=(0,4))
        self.detail('This app only creates a file. It never connects to your instrument.')
        self.footer=label(box,'Kári / karigardarsson   •   Modified work derived from DigiKit   •   digikit by Em D - https://github.com/ElekLabs/digikit',12,muted)
        self.footer.pack(anchor='w')
        self.refresh()
        root.update_idletasks()
        root.minsize(box.winfo_reqwidth(),box.winfo_reqheight())
        root.protocol('WM_DELETE_WINDOW',self.close)
        root.after(100,self.poll)

    def selected(self):
        return tuple(k for k,v in self.flags.items() if v.get())

    def refresh(self):
        keys=self.selected()
        if self.saved and not self.busy:
            self.status.configure(text='Previous firmware saved   /   Build again for changes')
        for k,card in self.cards.items():
            card.configure(highlightbackground='#64edc5' if k in keys else '#344459')
        self.summary.configure(text='In this file   /   '+'  +  '.join(TOOLS[k][0] for k in keys) if keys else 'Select at least one tool to build.')
        self.build_button.configure(state='normal' if keys and not self.busy else 'disabled')
        self.name=OUTPUT_NAME if keys==FEATURES else 'DT2_OS117_'+'_'.join(keys).upper()+'.syx'
        if self.stock.get() and keys and self.output.get() in ('',self.auto):
            base=Path(self.stock.get()).with_name(self.name)
            dest=base
            i=2
            while dest.exists():
                dest=base.with_name(f'{base.stem}_{i}.syx')
                i+=1
            self.auto=str(dest)
            self.output.set(self.auto)

    def choose_stock(self):
        path=filedialog.askopenfilename(title='Choose official Digitakt II OS 1.17',filetypes=[('Firmware','*.syx')])
        if path:
            self.stock.set(path)
            self.refresh()

    def choose_output(self):
        path=filedialog.asksaveasfilename(title='Save new Sample Editing firmware',defaultextension='.syx',initialfile=self.name,filetypes=[('Firmware','*.syx')])
        if path:self.output.set(path)

    def paint(self):
        self.track.delete('all')
        for i in range(6):
            w=self.track.winfo_width()/6
            color='#64edc5' if i<(self.step-1 if self.busy else self.step) else '#344459'
            if self.busy and i==max(0,self.step-1):color='#ffca70'
            self.track.create_rectangle(i*w,0,(i+1)*w-3,7,fill=color,outline='')
            self.track.create_rectangle((i+1)*w-3,0,(i+1)*w,7,fill='#101722',outline='')

    def detail(self,text):
        self.log.configure(state='normal')
        self.log.delete('1.0','end')
        self.log.insert('1.0',text)
        self.log.see('1.0')
        self.log.configure(state='disabled')

    def show_file(self):
        if not self.saved:return
        try:
            if not self.saved.is_file():raise FileNotFoundError
            if sys.platform=='darwin':
                subprocess.Popen(['/usr/bin/open','-R',str(self.saved)])
            else:
                subprocess.Popen(['explorer.exe','/select,',str(self.saved)])
        except OSError:
            messagebox.showerror('Cannot show the file','Check the saved location:\n'+str(self.saved))

    def clock(self):
        seconds=int(time.monotonic()-self.started)
        self.elapsed.configure(text=f'{seconds//60:02}:{seconds%60:02}')

    def start(self):
        keys=self.selected()
        if self.busy or not keys:return
        if not self.stock.get() or not self.output.get():
            messagebox.showerror('Choose files','Choose your stock input and a new output filename.');return
        self.busy=True
        self.step=0
        self.started=time.monotonic()
        self.clock()
        self.saved=None
        self.reveal.configure(state='disabled')
        self.output_label.configure(text='New firmware')
        self.status.configure(text='Starting build…',fg='#ffca70')
        self.build_button.configure(text='Building…')
        self.detail('Please wait until the file has been verified and saved.')
        self.paint()
        for widget in self.controls:widget.configure(state='disabled')
        stock,output=self.stock.get(),self.output.get()
        def worker():
            try:self.events.put(('done',build_firmware(stock,output,lambda s:self.events.put(('progress',s)),features=keys)))
            except BuildError as exc:self.events.put(('error',str(exc)))
            except Exception:self.events.put(('error','Unexpected build failure. No verified output was committed.'))
        threading.Thread(target=worker,daemon=True).start()

    def poll(self):
        while not self.events.empty():
            kind,value=self.events.get()
            if kind=='progress':
                self.status.configure(text=f'Step {self.step+1} of 6   /   {value}')
                self.step+=1
                self.paint()
            else:
                self.busy=False
                for widget in self.controls:widget.configure(state='normal')
                self.build_button.configure(text='Build firmware')
                self.clock()
                self.refresh()
                if kind=='done':
                    self.step=6
                    self.saved=Path(value['path'])
                    self.status.configure(text='Firmware ready   /   Verified and saved',fg='#64edc5')
                    if Path(self.output.get()).resolve()==self.saved:
                        dest=self.saved
                        i=2
                        while dest.exists():
                            dest=self.saved.with_name(f'{self.saved.stem}_{i}.syx')
                            i+=1
                        self.output.set(str(dest))
                    self.output_label.configure(text='Next output')
                    self.reveal.configure(state='normal')
                    note='SHA-256  '+value['sha256']
                    try:remember(self.prefs,value['features'])
                    except OSError:note='Your selection could not be remembered.'
                    self.detail('Saved file   '+self.saved.name+'\n'+str(self.saved)+'\n'+note)
                else:
                    self.step=0
                    self.status.configure(text='Build stopped   /   File not ready',fg='#ff9b90')
                    self.detail(value)
                self.paint()
        if self.busy:self.clock()
        self.root.after(100,self.poll)

    def close(self):
        if self.busy:messagebox.showinfo('Build in progress','Please wait for the build to finish.');return
        self.root.destroy()

def main():
    if len(sys.argv)>1:
        parser=argparse.ArgumentParser(description='Build the selectable Sample Editing Pack from your own stock DT2 OS 1.17; no device access.')
        parser.add_argument('--build',required=True,metavar='STOCK.syx')
        parser.add_argument('--output',required=True,metavar='NEW.syx')
        parser.add_argument('--report',type=Path,metavar='NEW.json')
        parser.add_argument('--features',default=','.join(FEATURES),help='Comma-separated smart,lab,zoom,cfade')
        args=parser.parse_args()
        if args.report and (args.report.exists() or args.report.resolve() in (Path(args.build).resolve(),Path(args.output).resolve())):
            return 2
        if args.report and not args.report.parent.is_dir():return 2
        try:
            result=build_firmware(args.build,args.output,features=args.features.split(","));code=0
        except (BuildError,OSError) as exc:
            result={'status':'REJECTED','error':str(exc)};code=1
        if args.report:
            try:
                with args.report.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2,ensure_ascii=False)
            except OSError:return 2
        if sys.stdout:print(json.dumps(result,ensure_ascii=True))
        return code
    root=tk.Tk();Application(root);root.mainloop();return 0

if __name__=='__main__':
    raise SystemExit(main())

