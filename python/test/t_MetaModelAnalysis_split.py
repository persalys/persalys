#!/usr/bin/env python

import math

import openturns as ot
import openturns.testing as ott
import persalys

ot.RandomGenerator.SetSeed(0)

# Data
inputSample = ot.Sample([[float(i)] for i in range(20)])
inputSample.setDescription(["x"])
outputSample = ot.Sample(
    [[0.3 * point[0] ** 2 + 2.0 * point[0] + 1.0 + (point[0] % 3 - 1.0)]
     for point in inputSample]
)
outputSample.setDescription(["y"])
dataModel = persalys.DataModel("data", inputSample, outputSample)

# Same split as the analyses
percentage = 20
seed = 2
ot.RandomGenerator.SetSeed(seed)
testIndices = [
    int(value)
    for value in ot.KPermutationsDistribution(
        len(inputSample) * percentage // 100, len(inputSample)
    ).getRealization()
]
trainingIndices = [i for i in range(len(inputSample)) if i not in testIndices]
trainingInputSample = inputSample.select(trainingIndices)
trainingOutputSample = outputSample.select(trainingIndices)
testOutputSample = outputSample.select(sorted(testIndices))


def configure(analysis):
    analysis.setAnalyticalValidation(True)
    analysis.setTestSampleValidation(True)
    analysis.setTestSampleValidationPercentageOfPoints(percentage)
    analysis.setTestSampleValidationSeed(seed)
    analysis.setKFoldValidation(True)
    analysis.setKFoldValidationNumberOfFolds(4)
    analysis.setKFoldValidationSeed(3)
    analysis.setLeaveOneOutValidation(True)


def check_validation_samples(result):
    testValidation = result.getTestSampleValidation()
    assert testValidation.getMetaModelOutputSample().getSize() == len(testIndices)
    assert testValidation.getOutputSample().getSize() == len(testIndices)
    ott.assert_almost_equal(testValidation.getOutputSample(), testOutputSample)
    assert testValidation.getQ2().getSize() == 1
    assert math.isfinite(testValidation.getQ2()[0])

    kFoldValidation = result.getKFoldValidation()
    assert kFoldValidation.getMetaModelOutputSample().getSize() == len(
        trainingIndices
    )
    assert kFoldValidation.getOutputSample().getSize() == len(trainingIndices)
    ott.assert_almost_equal(kFoldValidation.getOutputSample(), trainingOutputSample)
    assert kFoldValidation.getQ2().getSize() == 1
    assert math.isfinite(kFoldValidation.getQ2()[0])

    looValidation = result.getLeaveOneOutValidation()
    assert looValidation.getMetaModelOutputSample().getSize() == len(
        trainingIndices
    )
    assert looValidation.getOutputSample().getSize() == len(trainingIndices)
    ott.assert_almost_equal(looValidation.getOutputSample(), trainingOutputSample)
    assert looValidation.getQ2().getSize() == 1
    assert math.isfinite(looValidation.getQ2()[0])


# Polynomial regression: retained coefficients must match a fit on the sole
# training subset.
regression = persalys.PolynomialRegressionAnalysis("regression", dataModel)
regression.setDegree(1)
regression.setStepwise(False)
configure(regression)
regression.run()
regressionResult = regression.getResult()
actualPredictions = regressionResult.getMetaModel().getFunction()(inputSample)
expectedPredictions = ot.LinearModelAlgorithm(
    trainingInputSample, trainingOutputSample
).getResult().getMetaModel()(inputSample)
fullPredictions = ot.LinearModelAlgorithm(
    inputSample, outputSample
).getResult().getMetaModel()(inputSample)
ott.assert_almost_equal(actualPredictions, expectedPredictions)
assert max(
    abs(actualPredictions[i, 0] - fullPredictions[i, 0])
    for i in range(actualPredictions.getSize())
) > 1e-3
check_validation_samples(regressionResult)

# Gaussian process: the retained metamodel must be conditioned on the training
# subset only.
covarianceModel = ot.SquaredExponential(1)
kriging = persalys.KrigingAnalysis("kriging", dataModel)
kriging.setCovarianceModel(covarianceModel)
kriging.setOptimizeParameters(False)
configure(kriging)
kriging.run()
krigingResult = kriging.getResult()
actualPredictions = krigingResult.getMetaModel().getFunction()(inputSample)
fitter = ot.GaussianProcessFitter(
    trainingInputSample,
    trainingOutputSample,
    covarianceModel,
    ot.ConstantBasisFactory(1).build(),
)
fitter.setOptimizeParameters(False)
fitter.run()
expectedRegression = ot.GaussianProcessRegression(fitter.getResult())
expectedRegression.run()
expectedPredictions = expectedRegression.getResult().getMetaModel()(inputSample)
ott.assert_almost_equal(actualPredictions, expectedPredictions)
fullFitter = ot.GaussianProcessFitter(
    inputSample,
    outputSample,
    covarianceModel,
    ot.ConstantBasisFactory(1).build(),
)
fullFitter.setOptimizeParameters(False)
fullFitter.run()
fullRegression = ot.GaussianProcessRegression(fullFitter.getResult())
fullRegression.run()
fullPredictions = fullRegression.getResult().getMetaModel()(inputSample)
assert max(
    abs(actualPredictions[i, 0] - fullPredictions[i, 0])
    for i in range(actualPredictions.getSize())
) > 1e-6
check_validation_samples(krigingResult)

# Functional chaos: retained coefficients must match a chaos built on the
# training subset with the same input distribution.
chaos = persalys.FunctionalChaosAnalysis("chaos", dataModel)
chaos.setChaosDegree(2)
chaos.setSparseChaos(False)
configure(chaos)
chaos.run()
chaosResult = chaos.getResult()
chaosDegree = 2
ot.ResourceMap.SetAsUnsignedInteger(
    "FunctionalChaosAlgorithm-MaximumTotalDegree", chaosDegree
)
ot.ResourceMap.SetAsBool("FunctionalChaosAlgorithm-Sparse", False)
expectedChaos = ot.FunctionalChaosAlgorithm(
    trainingInputSample, trainingOutputSample, chaos.getDistribution()
)
expectedChaos.run()
fullChaos = ot.FunctionalChaosAlgorithm(
    inputSample, outputSample, chaos.getDistribution()
)
fullChaos.run()
actualCoefficients = chaosResult.getFunctionalChaosResult().getCoefficients()
expectedCoefficients = expectedChaos.getResult().getCoefficients()
fullCoefficients = fullChaos.getResult().getCoefficients()
ott.assert_almost_equal(actualCoefficients, expectedCoefficients)
assert max(
    abs(actualCoefficients[i, 0] - fullCoefficients[i, 0])
    for i in range(actualCoefficients.getSize())
) > 1e-3
check_validation_samples(chaosResult)
