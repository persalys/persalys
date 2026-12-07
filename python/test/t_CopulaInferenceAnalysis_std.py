#! /usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys
import os

myStudy = persalys.Study("myStudy")

# Model
filename = "data2.csv"
ot.RandomGenerator.SetSeed(0)
R = ot.CorrelationMatrix(4)
R[0, 3] = 0.9
distribution = ot.JointDistribution([ot.Normal(), ot.Normal(), ot.Normal(), ot.Gumbel()], ot.NormalCopula(R))
sample = distribution.getSample(300)
sample.setDescription(["X0", "X1", "X2", "X3"])
sample.exportToCSVFile(filename, ",")
columns = [0, 2, 3]
importedDataset = persalys.ImportedDataset(filename, columns)
model = persalys.DataModel("myDataModel", importedDataset)
myStudy.add(model)

# Dependencies inference analysis ##
analysis = persalys.CopulaInferenceAnalysis("analysis", model)
variables = ["X0", "X3"]
factories = [ot.ClaytonCopulaFactory(),
             ot.FrankCopulaFactory(),
             ot.GumbelCopulaFactory(),
             ot.NormalCopulaFactory(),
             ot.StudentCopulaFactory()]
analysis.setDistributionsFactories(variables, factories)
analysis.setLevel(0.1)
# Reduce the bootstrap cost of the Kolmogorov-Smirnov test
ot.ResourceMap.SetAsUnsignedInteger("FittingTest-CopulaMinimumSamplingSize", 10)
ot.ResourceMap.SetAsUnsignedInteger("FittingTest-CopulaMaximumSamplingSize", 100)
ot.ResourceMap.SetAsScalar("FittingTest-CopulaPrecision", 0.05)
myStudy.add(analysis)

analysis.run()

result = analysis.getResult()
inferenceSet = result.getCopulaInferenceSetResult(variables)
assert list(inferenceSet.getSetOfVariablesNames()) == ["X0", "X3"]
assert len(inferenceSet.getTestedDistributions()) == 5
assert [d.getImplementation().getClassName() for d in inferenceSet.getTestedDistributions()] == [
    "ClaytonCopula",
    "FrankCopula",
    "GumbelCopula",
    "NormalCopula",
    "StudentCopula",
]
ott.assert_almost_equal(inferenceSet.getBICResults(), [-1.1243, -1.51731, -1.52743, -1.68148, -1.66472], 1e-4)
testResults = inferenceSet.getTestResults()
ott.assert_almost_equal([t.getStatistic() for t in testResults], [0.0415848, 0.0229947, 0.0174158, 0.0135389, 0.0137472], 1e-4)
ott.assert_almost_equal(
    [t.getPValue() for t in testResults], [0.0, 0.172414, 0.925, 1.0, 1.0], 1e-2, 1e-2
)
assert [t.getBinaryQualityMeasure() for t in testResults] == [False, True, True, True, True]

# script
script = myStudy.getPythonScript()
exec(script)

os.remove(filename)
