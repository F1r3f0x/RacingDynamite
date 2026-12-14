"""Read authentic installed/disc assets; write only disposable runtime copies."""
import hashlib
import struct
from pathlib import Path, PurePosixPath
from windows_target import ROOT, SHA256, TARGET, verify_target

INSTALLATION=ROOT/'Ignition/Ignition'
DISC=INSTALLATION/'game.gog'

def digest(data):
    return hashlib.sha256(data).hexdigest()

def relative_asset(name):
    path=PurePosixPath(name.replace('\\','/'))
    if path.is_absolute() or not path.parts or any(p in ('..','.') or ':' in p or '\0' in p for p in path.parts):
        raise ValueError('Expected an installation-relative asset path')
    return path

class IgnitionDisc:
    """Checked ISO9660 reader for the supplied MODE1/2352 data track.

    No mount, original-file edits, fixed content LBAs, or DOS binary evidence.
    Both-endian extents/sizes and each accessed sector's sync/mode are checked.
    The disc's Windows executable must match the primary installed target.
    """
    def __init__(self, path=DISC, *, target=TARGET):
        verify_target(target)
        self.path=Path(path)
        self.raw_size=self.path.stat().st_size
        if self.raw_size%2352:
            raise ValueError('Incomplete raw disc sector')
        self.capacity=self.raw_size//2352*2048
        self.directories={}
        pvd=self.read(16*2048,2048)
        if pvd[:7]!=b'\x01CD001\x01':
            raise ValueError('Expected ISO9660 primary volume descriptor')
        self.root=self.record(pvd[156:156+pvd[156]])
        executable=self.lookup('IGN_WIN.EXE')
        if executable['directory'] or digest(self.read(executable['lba']*2048,executable['size']))!=SHA256:
            raise ValueError('Disc Windows executable differs from primary IGN_WIN.EXE')
        with self.path.open('rb') as source:
            self.sha256=hashlib.file_digest(source,'sha256').hexdigest()

    def read(self,offset,size):
        if offset<0 or size<0 or offset+size>self.capacity:
            raise ValueError('Disc logical extent exceeds supplied data track')
        result=bytearray()
        with self.path.open('rb') as source:
            while size:
                sector,within=divmod(offset,2048)
                source.seek(sector*2352)
                header=source.read(16)
                if header[:12]!=b'\0'+b'\xff'*10+b'\0' or header[15]!=1:
                    raise ValueError('Expected raw MODE1 sector')
                count=min(size,2048-within)
                source.seek(within,1)
                part=source.read(count)
                if len(part)!=count:
                    raise ValueError('Truncated sector payload')
                result+=part;offset+=count;size-=count
        return bytes(result)

    def record(self,data):
        if len(data)<34 or data[0]!=len(data) or data[32]>len(data)-33:
            raise ValueError('Malformed ISO directory record')
        lba=struct.unpack_from('<I',data,2)[0]
        size=struct.unpack_from('<I',data,10)[0]
        if lba!=struct.unpack_from('>I',data,6)[0] or size!=struct.unpack_from('>I',data,14)[0]:
            raise ValueError('Inconsistent ISO both-endian extent')
        if data[1] or data[26] or data[27] or data[25]&0x80:
            raise ValueError('Extended/interleaved/multi-extent assets unsupported')
        if lba*2048+size>self.capacity:
            raise ValueError('Directory asset extent exceeds track')
        return dict(lba=lba,size=size,directory=bool(data[25]&2),
            name=data[33:33+data[32]].decode('ascii'))

    def children(self,directory):
        key=(directory['lba'],directory['size'])
        if key not in self.directories:
            payload=self.read(key[0]*2048,key[1]);position=0;entries={}
            while position<len(payload):
                length=payload[position]
                if not length:
                    position=(position//2048+1)*2048
                    continue
                if position%2048+length>2048:
                    raise ValueError('Directory record crosses sector')
                entry=self.record(payload[position:position+length]);position+=length
                if entry['name'] in ('\0','\1'):
                    continue
                name=entry['name'].split(';')[0].upper()
                if name in entries:
                    raise ValueError('Ambiguous disc directory name')
                entries[name]=entry
            self.directories[key]=entries
        return self.directories[key]

    def lookup(self,name):
        current=self.root
        for component in relative_asset(name).parts:
            if not current['directory']:
                raise ValueError('File used as disc parent directory')
            current=self.children(current)[component.upper()]
        return current

    def asset(self,name):
        entry=self.lookup(name)
        if entry['directory']:
            raise ValueError('Expected file asset')
        data=self.read(entry['lba']*2048,entry['size'])
        return data,dict(kind='authentic-disc',path=self.path.relative_to(ROOT).as_posix(),
            disc_sha256=self.sha256,disc_windows_sha256=SHA256,
            iso_path=relative_asset(name).as_posix(),lba=entry['lba'],size=entry['size'])

def disposable_runtime(runtime):
    """Legacy standalone runtime or the current worker's isolated runtime only."""
    if runtime.is_relative_to((ROOT / 'build/runtime').resolve()):
        return True
    return False


def materialize(runtime,specifications):
    """Copy fixed-hash original assets, preferring existing installation files.

    specifications maps exact relative names to expected SHA256 values. A missing
    installed file is read from the verified disc without changing installation.
    Destination must be within the repository's disposable build/runtime tree.
    """
    verify_target()
    runtime=Path(runtime).resolve()
    if not disposable_runtime(runtime):
        raise ValueError('Asset copies require disposable build/runtime destination')
    disc=None;manifest=[]
    for name,expected in specifications.items():
        relative=relative_asset(name);source=INSTALLATION/Path(relative)
        if source.is_file():
            data=source.read_bytes()
            provenance=dict(kind='authentic-installation',path=source.relative_to(ROOT).as_posix())
        else:
            if disc is None:disc=IgnitionDisc()
            data,provenance=disc.asset(name)
        actual=digest(data)
        if actual!=expected:
            raise ValueError('Asset fingerprint mismatch: '+name)
        destination=runtime/Path(relative)
        if not destination.resolve().is_relative_to(runtime):
            raise ValueError('Asset destination escapes runtime')
        destination.parent.mkdir(parents=True,exist_ok=True)
        destination.write_bytes(data)
        manifest.append(dict(asset=relative.as_posix(),sha256=actual,bytes=len(data),source=provenance))
    return manifest

def validate_materialized(runtime,manifest):
    """Recheck copied bytes and fresh protected sources after native execution."""
    runtime=Path(runtime).resolve()
    if not disposable_runtime(runtime):
        raise ValueError('Expected disposable runtime directory')
    discs={}
    for row in manifest:
        copied=runtime/Path(relative_asset(row['asset']))
        if not copied.resolve().is_relative_to(runtime) or digest(copied.read_bytes())!=row['sha256']:
            raise ValueError('Changed copied asset: '+row['asset'])
        source=row['source'];path=ROOT/source['path']
        if source['kind']=='authentic-installation':
            if digest(path.read_bytes())!=row['sha256']:
                raise ValueError('Changed protected installation asset')
        elif source['kind']=='authentic-disc':
            if path not in discs:
                with path.open('rb') as stream:discs[path]=hashlib.file_digest(stream,'sha256').hexdigest()
            if discs[path]!=source['disc_sha256']:
                raise ValueError('Changed protected disc source')
        else:
            raise ValueError('Unknown original asset provenance')
