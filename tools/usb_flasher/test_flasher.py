import tempfile, unittest
from pathlib import Path
from thermion_usb_flasher import parse_address, make_plan
class FlashPlanTests(unittest.TestCase):
 def test_address(self): self.assertEqual(parse_address("0x10000"),0x10000)
 def test_alignment(self):
  with self.assertRaises(ValueError): parse_address("0x1001")
 def test_overlap(self):
  with tempfile.TemporaryDirectory() as d:
   a=Path(d)/"a.bin"; b=Path(d)/"b.bin"; a.write_bytes(b"A"*8192); b.write_bytes(b"B"*4096)
   with self.assertRaises(ValueError): make_plan([(str(a),"0x1000"),(str(b),"0x2000")])
 def test_valid_plan(self):
  with tempfile.TemporaryDirectory() as d:
   a=Path(d)/"a.bin"; b=Path(d)/"b.bin"; a.write_bytes(b"A"*128); b.write_bytes(b"B"*256)
   p=make_plan([(str(a),"0x0"),(str(b),"0x10000")]); self.assertEqual(len(p),2); self.assertEqual(len(p[0].sha256),64)
if __name__=="__main__": unittest.main(verbosity=2)


 def test_missing_flash_offset_is_rejected(self):
  with tempfile.TemporaryDirectory() as d:
   a=Path(d)/"app.bin"; a.write_bytes(b"A"*128)
   with self.assertRaisesRegex(ValueError,"address"):
    make_plan([(str(a),"")])
