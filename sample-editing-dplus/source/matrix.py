"""Re-extract the outputs of the packaged program. No device I/O."""
from reference import c, reference, Path, os, sys, tempfile, json
import subprocess,struct

def verify(exe,stock,destination):
    root,m=c.checked_resources()
    tool=c.firmware_tool(root)
    assert c.sha256_file(stock)==c.STOCK_SHA256
    rows=[]
    with tempfile.TemporaryDirectory(prefix='DT2 Kári ') as tmp:
        t=Path(tmp)
        orig=c.extract(tool,stock,t/'in')
        stockmain=orig[c.MAIN].read_bytes()
        for mask in range(15,0,-1):
            keys=[k for i,k in enumerate(('smart','lab','zoom','cfade')) if mask>>i&1]
            out=t/f'{mask}.syx'
            report=t/f'{mask}.json'
            subprocess.run([exe,'--build',stock,'--output',out,'--features',','.join(keys),'--report',report],check=True,timeout=300)
            r=json.loads(report.read_text(encoding='utf-8'))
            assert r['features']==keys and r['sha256']==c.sha256_file(out)
            if mask==15:assert r['sha256']==c.OUTPUT_SHA256
            final=c.extract(tool,out,t/str(mask))
            for n in c.SECTION_FILES-{c.MAIN}:
                kind='output' if mask&8 and n=='section_7_blob.bin' else 'stock'
                assert c.sha256_file(final[n])==m['sections'][n][kind+'_sha256']
            data=final[c.MAIN].read_bytes()
            assert data==reference(stockmain,root,m,mask)
            segments={}
            offset=len(stockmain)
            while data[offset:offset+4]!=b'\xff'*4:
                size,addr,bss=struct.unpack_from('>III',data,offset)
                offset+=12
                assert size and addr not in segments
                segments[addr]=data[offset:offset+size]
                offset+=size
            assert offset+4==len(data) and b'digikit by Em D' in segments[0x47ed0000]
            assert (0x47fb0000 in segments)==bool(mask&3)
            if mask&1:
                assert bytes.fromhex('4ef947fb1476') in segments[0x47f80000]
                assert bytes.fromhex('4eb947fb0000') in segments[0x47fb1000]
            if mask&2:assert bytes.fromhex('4ef947fb0000') in segments[0x47ee0000]
            if mask&8:assert bytes.fromhex('000000fa23c04293ba78') in segments[0x47fa0000]
            for addr,bit in [(0x400181fe,4),(0x400184ea,4),(0x401c4de4,8),(0x40020960,2),(0x40019c20,1)]:
                a=addr-c.MAIN_BASE
                assert (data[a:a+4]!=stockmain[a:a+4])==bool(mask&bit)
            rows.append(dict(mask=mask,features=keys,sha256=r['sha256'],main_sha256=c.sha(data),
                section_checks=6,sites=39,modules=r['modules'],dsp='CFADE' if mask&8 else 'stock'))
            print(mask,keys,'PASS',flush=True)
        for n,source,keys in [('empty',stock,''),('stacked',out,'lab'),('unknown',stock,'other'),('duplicate',stock,'lab,lab')]:
            target=t/(n+'.syx')
            result=subprocess.run([exe,'--build',source,'--output',target,'--features',keys],timeout=300)
            assert result.returncode==1 and not target.exists()
    assert len(set(r['sha256'] for r in rows))==15
    destination.write_text(json.dumps(dict(status='PASS',results=rows,rejected=['empty','stacked','unknown','duplicate']),indent=2))

if __name__=='__main__':
    verify(Path(sys.argv[1]).resolve(),Path(os.environ['DT2_TEST_STOCK']),Path(sys.argv[2]))

