import io, json, tempfile, unittest
from pathlib import Path
from flight_report import summarize, estimate, metrics, read_frames


class Segments(unittest.TestCase):
    def setUp(self):
        self.dir=tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.p=Path(self.dir.name)/"f.csv"
    def make(self, ms, machine, version="v1", route="loop", hz=72):
        self.p.write_text("segment,dt_ms\n"+("Cloud,%s\n"%ms)*240+"Dive,9\n", encoding="utf-8")
        return summarize(self.p,hz,machine,version,route)
    def test_weighting(self):
        self.p.write_text("\ufeffsegment,dt_ms\nA,10\nB,10\nB,105\nA,35\n",encoding="utf-8")
        d=summarize(self.p,50,"host","r2","loop")
        self.assertEqual(d["total"]["fps"],25)
        self.assertEqual(d["segments"]["B"]["over_100ms"],1)
        self.assertEqual(d["largest_intervals"][0]["after"],"A")
        self.assertEqual(d["largest_intervals"][0]["at_s"],.02)
        self.assertTrue(d["total"]["short_sample"])
    def test_quantiles_and_border(self):
        d=metrics([20,10,50,30],20)
        self.assertEqual(d["p50_ms"],25)
        self.assertEqual(d["p95_ms"],47)
        self.assertEqual(d["over_budget"],2)
        self.assertEqual(d["over_two_periods"],1)
    def test_format(self):
        for x in ("","Launch,0","A,nan","A,inf","A,-1","A,1,2","ALL,2",",5"):
            self.p.write_text("segment,dt_ms\n"+x,encoding="utf8")
            with self.assertRaises(ValueError):read_frames(self.p)
        self.p.write_text("fps\n17", encoding="utf8")
        with self.assertRaises(ValueError):read_frames(self.p)
    def test_pairs(self):
        a=self.make(10,"host")
        b=self.make(15,"neo3")
        c=self.make(12,"host","v2")
        d=self.make(24,"neo3","v2")
        e=self.make(13,"host","v3")
        p=estimate([(a,b),(c,d)],e,"neo3")["segments"]
        self.assertEqual(p["Cloud"]["p95_ms"],22.75)
        self.assertEqual(p["Cloud"]["observed_range_ms"],[19.5,26])
        self.assertEqual(p["Dive"]["status"],"insufficient")
        with self.assertRaises(ValueError):estimate([(a,b)],e,"neo3")
        with self.assertRaises(ValueError):estimate([(a,b),(c,d)],a,"neo3")
        with self.assertRaises(ValueError):estimate([(a,b),(a,b)],e,"neo3")
        with self.assertRaises(ValueError):estimate([(a,b),(c,d)],e,"space-pro")
        with self.assertRaises(ValueError):estimate([(a,d),(c,b)],e,"neo3")
        for x in [self.make(11,"emulator"),self.make(11,"neo3","v1","different"),
                  self.make(11,"neo3","v1","loop",90)]:
            with self.assertRaises(ValueError):estimate([(a,x),(c,d)],e,"neo3")


if __name__=="__main__":
    unittest.main()
