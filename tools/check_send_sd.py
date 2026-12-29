"""Exercise the USB uploader without a serial device or pyserial."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import runpy
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch


class UploadTest(unittest.TestCase):
    def invoke(self, replies, *args):
        cli = Path(__file__).with_name("send_sd.py")
        device = Mock()
        device.readline.side_effect = replies
        with tempfile.TemporaryDirectory() as tmp:
            sprite = Path(tmp) / "p838.bin"
            sprite.write_bytes(b"x" * 2049)
            with (patch.dict(sys.modules, {"serial": Mock(Serial=Mock(return_value=device))}),
                  patch("sys.argv", [str(cli), "--port", "fake", *args]),
                  patch("glob.glob", return_value=[str(sprite)]),
                  patch("time.sleep"), redirect_stdout(StringIO())):
                runpy.run_path(str(cli), run_name="__main__")
        return [entry.args[0] for entry in device.write.call_args_list]

    def test_full_transfer(self):
        writes = self.invoke([b"OK", b"#", b"#", b"DONE"])
        self.assertEqual(writes, [b"PUT mons/p838.bin 2049\n", b"x" * 2048, b"x"])

    def test_rejected_transfers_exit_with_failure(self):
        for replies in ([b"ERR"], [b"OK", b"#", b"ERR"], [b"OK", b"#", b"#", b"ERR"]):
            with self.subTest(replies=replies):
                with self.assertRaises(SystemExit) as error:
                    self.invoke(replies)
                self.assertTrue(error.exception.code)

    def test_failed_listing(self):
        with self.assertRaises(SystemExit) as error:
            self.invoke([b"ERR"], "--ls")
        self.assertTrue(error.exception.code)


if __name__ == "__main__":
    unittest.main()
