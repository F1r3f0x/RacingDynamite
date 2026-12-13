"""Guard original assets and check the raw-disc reader's physical interpretation."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from windows_assets import IgnitionDisc,materialize,relative_asset,ROOT

class WindowsAssetsTests(unittest.TestCase):

    def test_path_escape_and_namespace_rejected(self):
        for name in ('../IGN_WIN.EXE','C:/IGN_WIN.EXE','/IGN_WIN.EXE','//server/file','x:stream','x\0file',''):
            with self.subTest(name=name),self.assertRaises(ValueError):relative_asset(name)

    def test_installation_cannot_be_destination(self):
        with patch('windows_assets.verify_target'),self.assertRaises(ValueError):
            materialize(ROOT/'Ignition/Ignition',{'marker':'not-a-hash'})

    def test_read_across_raw_sector_boundary(self):
        header=b'\0'+b'\xff'*10+b'\0'+b'\0\0\0\x01'
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/'test.bin'
            path.write_bytes(header+b'A'*2048+bytes(288)+header+b'B'*2048+bytes(288))
            disc=IgnitionDisc.__new__(IgnitionDisc);disc.path=path;disc.capacity=4096
            self.assertEqual(disc.read(2040,24),b'A'*8+b'B'*16)
            for offset,size in ((-1,1),(4096,1),(0,-1)):
                with self.assertRaises(ValueError):disc.read(offset,size)
            damaged=bytearray(path.read_bytes());damaged[2352+15]=2;path.write_bytes(damaged)
            with self.assertRaises(ValueError):disc.read(2048,1)

    @staticmethod
    def record():
        data=bytearray(34);data[0]=34
        struct.pack_into('<I',data,2,1);struct.pack_into('>I',data,6,1)
        struct.pack_into('<I',data,10,2048);struct.pack_into('>I',data,14,2048)
        data[32]=1;data[33]=ord('X')
        return data

    def test_both_endian_record_and_extent_validation(self):
        disc=IgnitionDisc.__new__(IgnitionDisc);disc.capacity=4096
        self.assertEqual(disc.record(self.record()),dict(lba=1,size=2048,directory=False,name='X'))
        for offset,value in ((6,1),(14,1),(1,1),(26,1),(27,1),(25,128),(32,2)):
            data=self.record();data[offset]=value
            with self.subTest(offset=offset),self.assertRaises(ValueError):disc.record(data)
        disc.capacity=4095
        with self.assertRaises(ValueError):disc.record(self.record())

    def test_disc_identity_is_mandatory(self):
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/'invalid.bin';path.write_bytes(bytes(2352*17))
            with patch('windows_assets.verify_target'),self.assertRaises(ValueError):IgnitionDisc(path)
            pvd=bytearray(2048);pvd[:7]=b'\x01CD001\x01';record=self.record();record[25]=2;pvd[156:190]=record
            with patch('windows_assets.verify_target'),patch.object(IgnitionDisc,'read',side_effect=[bytes(pvd),b'wrong executable']), \
                 patch.object(IgnitionDisc,'lookup',return_value=dict(directory=False,lba=1,size=16)),self.assertRaisesRegex(ValueError,'differs'):
                IgnitionDisc(path)

if __name__=='__main__':unittest.main()
