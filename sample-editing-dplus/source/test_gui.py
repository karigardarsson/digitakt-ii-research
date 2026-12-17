"""Tk layout, all 16 states, persistence and real asynchronous build."""
import os,sys,tempfile,time
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,os.environ.get('DT2_BUILDER_SOURCE',str(Path(__file__).parent/'builder-source')))
import builder_gui as g

def exercise(app):
    root=app.root
    root.update()
    assert app.header_icon.width()==app.header_icon.height()==32
    assert app.selected()==g.FEATURES
    assert len(app.images)==4 and all(i.width() in (128,256) for i in app.images)
    assert 'digikit by Em D - https://github.com/ElekLabs/digikit' in app.footer.cget('text')
    assert app.status['text'].startswith('Choose') and app.log.cget('state')=='disabled'
    for mask in range(16):
        expected=tuple(k for i,k in enumerate(g.FEATURES) if mask>>i&1)
        for k,check in zip(g.FEATURES,app.checks):
            if (k in app.selected())!=(k in expected):check.invoke()
        root.update()
        assert app.selected()==expected
        assert str(app.build_button['state'])==('normal' if mask else 'disabled')
        for k in g.FEATURES:assert (g.TOOLS[k][0] in app.summary['text'])==(k in expected)
    for card in app.cards.values():
        assert card.winfo_width()>=card.winfo_reqwidth()
        for w in card.winfo_children():
            assert w.winfo_y()+w.winfo_height()<=card.winfo_height()
    assert app.footer.winfo_rooty()+app.footer.winfo_height()<=root.winfo_rooty()+root.winfo_height()

def wait(app):
    stop=time.monotonic()+180
    while app.busy:
        assert time.monotonic()<stop
        app.root.update()
        time.sleep(.02)

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:
        t=Path(tmp)
        prefs=t/'selection.json'
        prefs.write_text('broken')
        r=g.tk.Tk()
        r.geometry('+20000+20000')
        a=g.Application(r,prefs)
        exercise(a)
        with patch.object(g.filedialog,'asksaveasfilename',return_value='') as dialog:
            a.choose_output()
            assert dialog.call_args.kwargs['initialfile']==g.OUTPUT_NAME
            assert dialog.call_args.kwargs['defaultextension']=='.syx'
        with patch.object(g.filedialog,'askopenfilename',return_value=str(t/'stock.syx')):
            a.choose_stock()
            assert Path(a.output.get()).name==g.OUTPUT_NAME
        a.checks[0].invoke()
        a.stock.set(os.environ['DT2_TEST_STOCK'])
        out=Path(a.output.get())
        seen=[]
        paint=a.paint
        def observe():
            seen.append((a.step,a.status['text']))
            paint()
        a.paint=observe
        a.start()
        assert a.busy and str(a.reveal['state'])=='disabled'
        wait(a)
        assert [i for i,msg in seen if msg.startswith('Step ')]==list(range(1,7)),seen
        assert a.saved==out.resolve() and 'Firmware ready' in a.status['text']
        assert str(a.saved) in a.log.get('1.0','end')
        assert str(a.reveal['state'])=='normal'
        with patch.object(g.subprocess,'Popen') as reveal:
            a.reveal.invoke()
            assert reveal.call_args.args[0][-1]==str(a.saved)
        print(seen)
        assert out.is_file() and g.previous(prefs)==('lab','zoom','cfade')
        assert a.output.get()!=str(out)
        a.checks[1].invoke()
        a.stock.set(str(out))
        a.start()
        wait(a)
        assert a.saved is None and 'Build stopped' in a.status['text']
        assert str(a.reveal['state'])=='disabled' and a.step==0
        assert 'Input rejected' in a.log.get('1.0','end')
        assert g.previous(prefs)==('lab','zoom','cfade')
        r.destroy()
        r=g.tk.Tk()
        r.withdraw()
        a=g.Application(r,prefs)
        assert a.selected()==('lab','zoom','cfade')
        r.destroy()
        print('PASS: 16 states, images, layout, attribution, dialogs, real asynchronous build, next filename, rejection and successful selection on reopen')
