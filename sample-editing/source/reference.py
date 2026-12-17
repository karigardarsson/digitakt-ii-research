"""Independent stock-based reference using the accepted patch order, for maintainers."""
import os,sys,struct,json,tempfile
from pathlib import Path
sys.path.insert(0,os.environ.get('DT2_BUILDER_SOURCE',str(Path(__file__).parent/'builder-source')))
import builder_core as c

def reference(stock,root,m,mask):
    data=bytearray(stock)
    for i,p in enumerate(m['patches']):
        bit=0 if i<3 else 2 if i<9 else 1 if i<14 else 4 if i<38 else 8
        a=p['address']-c.MAIN_BASE
        assert c.sha(stock[a:a+p['bytes']])==p['before_sha256']
        if not bit or mask&bit:
            data[a:a+p['bytes']]=bytes.fromhex(p['after'])
    for bit,p in zip((2,1,3,1,4,0,8),m['modules'],strict=True):
        if not bit or mask&bit:
            raw=(root/'assets'/p['file']).read_bytes()
            assert c.sha(raw)==p['sha256']
            data+=struct.pack('>III',len(raw),p['base'],p['bss'])+raw
    return bytes(data)+b'\xff'*4

if __name__=='__main__':
    stock=Path(os.environ['DT2_TEST_STOCK'])
    assert c.sha256_file(stock)==c.STOCK_SHA256
    root,m=c.checked_resources()
    tool=c.firmware_tool(root)
    with tempfile.TemporaryDirectory() as tmp:
        t=Path(tmp)
        orig=c.extract(tool,stock,t/'stock')
        c.verify_sections(orig,m,'stock')
        records={}
        for mask in range(15,0,-1):
            data=reference(orig[c.MAIN].read_bytes(),root,m,mask)
            (t/'main').write_bytes(data)
            dsp=orig['section_7_blob.bin'].read_bytes()
            if mask&8:dsp=c.apply_dsp(dsp,root)
            (t/'dsp').write_bytes(dsp)
            out=t/f'{mask}.syx'
            c.run_tool(tool,'-i',stock,'-c','3',t/'main','-c','7',t/'dsp','-l','0','-o',out)
            digest=c.sha256_file(out)
            if mask==15:assert digest==c.OUTPUT_SHA256
            records[str(mask)]=dict(main_sha256=c.sha(data),main_bytes=len(data),output_sha256=digest,output_bytes=out.stat().st_size)
            print(mask,digest,flush=True)
        assert len({v['output_sha256'] for v in records.values()})==15
        with open(sys.argv[1],'x') as f:json.dump(records,f,indent=2)

