#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys
import os

g = ot.SymbolicFunction(["x1", "x2"], ["x1+x2", "3*(x1+x2)", "x1*x2"])
f = persalys.FileMemoizeFunction(g, "fm.csv")
for i in range(5):
    f([1, 2])
    f([10 + i, 20 + i])
ott.assert_almost_equal(f.getCacheInput(), [[1, 2], [10, 20], [11, 21], [12, 22], [13, 23], [14, 24]])
ott.assert_almost_equal(
    f.getCacheOutput(), [[3, 9, 2], [30, 90, 200], [32, 96, 231], [34, 102, 264], [36, 108, 299], [38, 114, 336]]
)
assert f.getCacheHits() == 4
assert f.getCallsNumber() == 10
assert f.getEvaluationCallsNumber() == 6
g2 = ot.SymbolicFunction(["x1", "x2"], ["?"] * 3)
f2 = persalys.FileMemoizeFunction(g2, "fm.csv")
for i in range(5):
    f2([1, 2])
    f2([10 + i, 20 + i])
ott.assert_almost_equal(f2.getCacheInput(), [[1, 2], [10, 20], [11, 21], [12, 22], [13, 23], [14, 24]])
ott.assert_almost_equal(
    f2.getCacheOutput(), [[3, 9, 2], [30, 90, 200], [32, 96, 231], [34, 102, 264], [36, 108, 299], [38, 114, 336]]
)
assert f2.getCacheHits() == 10
assert f2.getCallsNumber() == 10
assert f2.getEvaluationCallsNumber() == 0

assert f.getCacheFile() == "fm.csv"
os.remove(f.getCacheFile())

# Memoized marginal (FileMemoizeEvaluation)
g_multi = ot.SymbolicFunction(["x"], ["x", "x^2", "x^3", "x^4", "x^5"])
memo_multi = persalys.FileMemoizeEvaluation(g_multi.getEvaluation(), "memo.csv")
memo_multi_func = ot.Function(memo_multi)
marginal = memo_multi_func.getMarginal([3, 1])
ott.assert_almost_equal(marginal([2.0]), [16.0, 4.0], 1e-12)

os.remove("memo.csv")
