"""Native macOS bundle entry point; the existing GUI and file-only CLI are reused."""
from pathlib import Path
import json,platform,sys,os
import builder_gui as gui
import builder_core as core

def self_test(destination):
    assert sys.platform=='darwin' and getattr(sys,'frozen',False)
    resources,manifest=core.checked_resources()
    assert core.firmware_tool(resources).name=='elektron-firmware-tool'
    import tempfile
    with tempfile.TemporaryDirectory() as folder:
        root=gui.tk.Tk()
        root.withdraw()
        app=gui.Application(root,Path(folder)/'selection.json')
        root.geometry('+20000+20000')
        root.deiconify()
        root.update()
        assert app.header_icon.width()==32
        assert app.selected()==core.FEATURES and len(app.images)==4
        assert app.status['text'].startswith('Choose')
        assert app.log.cget('state')=='disabled' and app.log.winfo_height()>=25
        assert 'digikit by Em D - https://github.com/ElekLabs/digikit' in app.footer.cget('text')
        for card in app.cards.values():
            for w in card.winfo_children():
                assert w.winfo_y()+w.winfo_height()<=card.winfo_height()
                assert w.winfo_width()>=w.winfo_reqwidth()
        for check in app.checks:check.invoke()
        assert not app.selected() and str(app.build_button['state'])=='disabled'
        for check in app.checks:check.invoke()
        assert app.selected()==core.FEATURES
    options={};original=gui.filedialog.asksaveasfilename
    try:
        gui.filedialog.asksaveasfilename=lambda **kw:options.update(kw) or ''
        app.choose_output()
    finally:gui.filedialog.asksaveasfilename=original
    assert options['defaultextension']=='.syx' and options['initialfile']==core.OUTPUT_NAME
    tk_version=root.tk.call('info','patchlevel');root.destroy()
    result=dict(status='PASS',native_architecture=platform.machine(),macOS=platform.mac_ver()[0],
                frozen=True,python=platform.python_version(),Tk=str(tk_version),
                native_resources_verified=True,GUI_created=True,layout_and_ready_log=True,
                attribution_preserved=True,save_dialog_default=options['initialfile'],
                output_sha256=core.OUTPUT_SHA256,stock_sha256=core.STOCK_SHA256)
    Path(destination).write_text(json.dumps(result,indent=2)+'\n')
    return 0

if __name__=='__main__':
    if len(sys.argv)==3 and sys.argv[1]=='--self-test':
        raise SystemExit(self_test(sys.argv[2]))
    raise SystemExit(gui.main())
