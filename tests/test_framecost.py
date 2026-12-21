import sys, tempfile, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from framecost import metrics, load, delta

class FrameTests(unittest.TestCase):
    def test_hit(self):
        a,b=metrics([10]*100),metrics([12.5]*100)
        self.assertAlmostEqual(delta(a,b)["fps_lost_pct"],20)
        self.assertEqual(delta(a,b)["extra_ms"],2.5)
        self.assertAlmostEqual(delta(b,a)["fps_lost_pct"],-25)
    def test_tail(self):
        m=metrics([10]*99+[50])
        self.assertEqual(m["one_percent_low_fps"],20)
        self.assertEqual(m["p99_ms"],10)
        self.assertAlmostEqual(m["average_fps"],1000/10.4)
    def test_csv(self):
        with tempfile.TemporaryDirectory() as d:
            f=Path(d)/"capture.csv"
            f.write_text("Application,FrameTime\n"+"Grid.exe,16.67\n"*100)
            self.assertEqual(len(load(f)),100)
            for s in ["Grid.exe,NaN","Grid.exe,0","Other.exe,16.67"]:
                with f.open("a") as stream: stream.write(s+"\n")
                with self.assertRaises(ValueError): load(f)
                f.write_text("Application,FrameTime\n"+"Grid.exe,16.67\n"*100)
            f.write_text("FrameTime\n10\n")
            with self.assertRaises(ValueError): load(f)
if __name__=="__main__":unittest.main()
