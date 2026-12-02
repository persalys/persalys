#!/usr/bin/env python

import openturns as ot
import openturns.testing as ott
import persalys

ot.RandomGenerator.SetSeed(0)

myStudy = persalys.Study("myStudy")
persalys.Study.Add(myStudy)

R = persalys.Input(
    "R", 700e6, ot.LogNormalMuSigma(750e6, 11e6).getDistribution(), "Parameter R"
)
C = persalys.Input("C", 2500e6, ot.Normal(2750e6, 250e6), "Parameter C")
gamma = persalys.Input("gam", 8.0, ot.Normal(10, 2), "Parameter gamma")
dist_strain = ot.Uniform(0, 0.07)
strain = persalys.Input("strain", 0.0, dist_strain, "Strain")
sigma = persalys.Output("sigma", "Stress (Pa)")
fakeSigma = persalys.Output("fakeSigma", "Stress (Pa)")

formula = ["R + C * (1 - exp(-gam * strain))", "2*(R + C * (1 - exp(-gam * strain)))"]
model = persalys.SymbolicPhysicalModel(
    "model1", [R, C, gamma, strain], [sigma, fakeSigma], formula
)
myStudy.add(model)

# generate observations
nbObs = 100
strainObs = dist_strain.getSample(nbObs)
strainObs.setDescription(["strain"])

stressSampleNoise = ot.Normal(0.0, 40.0e6).getSample(nbObs)
stressSample = ot.ParametricFunction(
    model.getFunction("sigma"), [0, 1, 2], [750e6, 2750e6, 10.0]
)(strainObs)

stressObs = stressSample + stressSampleNoise
stressObs.setDescription(["sigma"])
observations = persalys.Observations("obs1", model, strainObs, stressObs)

myStudy.add(observations)

# Least Squares linear
analysis = persalys.CalibrationAnalysis("myAnalysis", observations)
analysis.run()
myStudy.add(analysis)
assert analysis.getMethodName() == "LeastSquaresLinear"
assert not analysis.getResult().getCalibrationResult().isBayesian()
thetaMAP = analysis.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.47009e08, 2.73521e09, 10.1291], 1e-2, 1)
ci = analysis.getResult().getConfidenceInterval()
ott.assert_almost_equal(
    ci.getLowerBound(), [7.09899e08, 1.88246e09, -843.026], 1e-2, 1.0
)
ott.assert_almost_equal(
    ci.getUpperBound(), [7.84118e08, 3.58796e09, 863.284], 1e-2, 1.0
)

calibratedModel1 = analysis.getCalibratedModel()
posterior1 = analysis.getResult().getCalibrationResult().getParameterPosterior()
for i, name in enumerate(["R", "C", "gam"]):
    calibratedInput = calibratedModel1.getInputByName(name)
    assert calibratedInput.isStochastic()
    ott.assert_almost_equal(calibratedInput.getValue(), thetaMAP[i])
    ott.assert_almost_equal(
        calibratedInput.getDistribution().getStandardDeviation(),
        posterior1.getMarginal(i).getStandardDeviation(),
    )

# Least Squares Non linear
analysis2 = persalys.CalibrationAnalysis("myAnalysis2", observations)
analysis2.setMethodName("LeastSquaresNonlinear")
analysis2.setCalibratedInputs(["R", "C"], ot.Dirac([700e6, 2400e6]), ["gam"], [7.0])
analysis2.run()
myStudy.add(analysis2)
assert analysis2.getMethodName() == "LeastSquaresNonlinear"
assert not analysis2.getResult().getCalibrationResult().isBayesian()
thetaMAP = analysis2.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.73108e08, 3.55285e09], 1e-2, 1)
calibratedModel2 = analysis2.getCalibratedModel()
posterior2 = analysis2.getResult().getCalibrationResult().getParameterPosterior()
for i, (name, value) in enumerate(zip(["R", "C"], thetaMAP)):
    calibratedInput = calibratedModel2.getInputByName(name)
    assert calibratedInput.isStochastic()
    ott.assert_almost_equal(calibratedInput.getValue(), value)
    inputDistribution = calibratedInput.getDistribution()
    ott.assert_almost_equal(inputDistribution.getMean(), posterior2.getMarginal(i).getMean())
    ott.assert_almost_equal(
        inputDistribution.getStandardDeviation(),
        posterior2.getMarginal(i).getStandardDeviation(),
    )
fixedGamma = calibratedModel2.getInputByName("gam")
assert not fixedGamma.isStochastic()
ott.assert_almost_equal(fixedGamma.getValue(), 7.0)
assert calibratedModel2.getInputByName("strain").isStochastic()
# the original model must not be modified
assert model.getInputByName("R").isStochastic()
ott.assert_almost_equal(model.getInputByName("C").getValue(), 2500e6)

# Gaussian linear calibration
analysis3 = persalys.CalibrationAnalysis("myAnalysis3", observations)
sigmaStress = 1.0e7  # (Pa)
errorCovariance = ot.CovarianceMatrix(1)
errorCovariance[0, 0] = sigmaStress**2
analysis3.setMethodName("GaussianLinear")
analysis3.setErrorCovariance(errorCovariance)
analysis3.run()
myStudy.add(analysis3)
assert analysis3.getMethodName() == "GaussianLinear"
assert analysis3.getResult().getCalibrationResult().isBayesian()
thetaMAP = analysis3.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.48811e08, 2.78829e09, 9.89467], 1e-2, 1)
ci = analysis3.getResult().getConfidenceInterval()
ott.assert_almost_equal(
    ci.getLowerBound(), [7.41532e08, 2.63117e09, 9.20637], 1e-2, 1.0
)
ott.assert_almost_equal(
    ci.getUpperBound(), [7.5609e08, 2.9454e09, 10.583], 1e-2, 1.0
)
calibratedModel3 = analysis3.getCalibratedModel()
parameterDistribution = analysis3.getResult().getCalibrationResult().getParameterPosterior()
for i, name in enumerate(["R", "C", "gam"]):
    calibratedInput = calibratedModel3.getInputByName(name)
    assert calibratedInput.isStochastic()
    ott.assert_almost_equal(calibratedInput.getValue(), thetaMAP[i])
    inputDistribution = calibratedInput.getDistribution()
    posteriorMarginal = parameterDistribution.getMarginal(i)
    ott.assert_almost_equal(inputDistribution.getMean(), posteriorMarginal.getMean())
    ott.assert_almost_equal(
        inputDistribution.getStandardDeviation(), posteriorMarginal.getStandardDeviation()
    )
modelCorrelation = calibratedModel3.getCopula().getCorrelation()
posteriorCorrelation = parameterDistribution.getCopula().getCorrelation()
for i in range(3):
    for j in range(3):
        ott.assert_almost_equal(modelCorrelation[i, j], posteriorCorrelation[i, j])

# Gaussian non linear calibration
analysis4 = persalys.CalibrationAnalysis("myAnalysis4", observations)
analysis4.setMethodName("GaussianNonlinear")
analysis4.setErrorCovariance(errorCovariance)
analysis4.setBootStrapSize(50)
analysis4.setConfidenceIntervalLength(0.99)
optimizationAlgo = analysis4.getOptimizationAlgorithm()
optimizationAlgo.setMaximumCallsNumber(50)
optimizationAlgo.setMaximumAbsoluteError(1e-6)
analysis4.setOptimizationAlgorithm(optimizationAlgo)
analysis4.run()
myStudy.add(analysis4)
assert analysis4.getMethodName() == "GaussianNonlinear"
assert analysis4.getResult().getCalibrationResult().isBayesian()
thetaMAP = analysis4.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.47517e08, 2.83374e09, 9.58942], 1e-2, 1)
# With bootstrap, the result contains the distribution of the resampled MAP (a
# kernel mixture) rather than a posterior: the calibrated inputs are exported
# with the Gaussian distribution having the same mean and covariance.
assert not analysis4.getResult().getCalibrationResult().isParameterDistributionPosterior()
mapDistribution = analysis4.getResult().getCalibrationResult().getParameterPosterior()
calibratedModel4 = analysis4.getCalibratedModel()
for i, (name, value) in enumerate(zip(["R", "C", "gam"], thetaMAP)):
    calibratedInput = calibratedModel4.getInputByName(name)
    assert calibratedInput.isStochastic()
    ott.assert_almost_equal(calibratedInput.getValue(), value)
    inputDistribution = calibratedInput.getDistribution()
    ott.assert_almost_equal(inputDistribution.getMean(), mapDistribution.getMarginal(i).getMean())
    ott.assert_almost_equal(
        inputDistribution.getStandardDeviation(),
        mapDistribution.getMarginal(i).getStandardDeviation(),
    )
# the dependence between the calibrated inputs is transferred
assert not calibratedModel4.getCopula().hasIndependentCopula()
modelCorrelation = calibratedModel4.getCopula().getCorrelation()
for i in range(3):
    for j in range(3):
        if i != j:
            assert abs(modelCorrelation[i, j]) > 0.1
            assert (modelCorrelation[i, j] > 0.0) == (mapDistribution.getCovariance()[i, j] > 0.0)
assert calibratedModel4.getInputByName("strain").isStochastic()

# Gaussian non linear calibration with bounds
solverNames = persalys.CalibrationAnalysis.GetSolverNames(ot.Interval(), 3)
assert "TNC" in solverNames
boundedInterval = ot.Interval([1.0e8, 1.0e9, 0.0], [1.0e9, 5.0e9, 20.0])
solverNamesBounds = persalys.CalibrationAnalysis.GetSolverNames(boundedInterval, 3)
assert len(solverNamesBounds) > 0
analysis4b = persalys.CalibrationAnalysis("myAnalysis4b", observations)
analysis4b.setMethodName("GaussianNonlinear")
analysis4b.setErrorCovariance(errorCovariance)
analysis4b.setBounds(boundedInterval)
assert analysis4b.getBounds().getLowerBound() == boundedInterval.getLowerBound()
analysis4b.setOptimizationAlgorithm(ot.OptimizationAlgorithm.GetByName("TNC"))
analysis4b.run()
myStudy.add(analysis4b)
thetaMAP = analysis4b.getResult().getCalibrationResult().getParameterMAP()
assert boundedInterval.contains(thetaMAP)
ott.assert_almost_equal(thetaMAP, [7.47517e08, 2.83374e09, 9.58942], 1e-2, 1)

# - check bounds exceptions
with ott.assert_raises(Exception):
    analysis4b.setBounds(ot.Interval([0.0, 0.0], [1.0, 1.0]))
# bounds must contain the prior mean
with ott.assert_raises(Exception):
    analysis4b.setBounds(ot.Interval([1.0e9, 1.0e9, 0.0], [2.0e9, 5.0e9, 20.0]))

# Linear calibrations with bounds
analysis1b = persalys.CalibrationAnalysis("myAnalysis1b", observations)
analysis1b.setBounds(boundedInterval)
analysis1b.run()
thetaMAP = analysis1b.getResult().getCalibrationResult().getParameterMAP()
assert boundedInterval.contains(thetaMAP)

analysis3b = persalys.CalibrationAnalysis("myAnalysis3b", observations)
analysis3b.setMethodName("GaussianLinear")
analysis3b.setErrorCovariance(errorCovariance)
analysis3b.setBounds(boundedInterval)
analysis3b.run()
thetaMAP = analysis3b.getResult().getCalibrationResult().getParameterMAP()
assert boundedInterval.contains(thetaMAP)


# analysis check

# - check two outputs
stressObs.stack(stressObs * 2)
stressObs.setDescription(["sigma", "fakeSigma"])

observations2 = persalys.Observations("obs2", model, strainObs, stressObs)

analysis5 = persalys.CalibrationAnalysis("myAnalysis5", observations2)
analysis5.run()
thetaMAP = analysis5.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.47009e08, 2.73521e09, 10.1291], 1e-2, 1)
ci = analysis5.getResult().getConfidenceInterval()
ott.assert_almost_equal(
    ci.getLowerBound(), [7.20969e08, 2.13683e09, -588.532], 1e-2, 1.0
)
ott.assert_almost_equal(
    ci.getUpperBound(), [7.73048e08, 3.33358e09, 608.79], 1e-2, 1.0
)

fakeIn = persalys.Input("fakeIn")
model.addInput(fakeIn)

# - check fixed input order
analysis6 = persalys.CalibrationAnalysis("myAnalysis6", observations)
analysis6.setCalibratedInputs(
    ["R", "C"], ot.Dirac([700e6, 2500e6]), ["fakeIn", "gam"], [0.0, 7.0]
)
analysis6.run()
thetaMAP = analysis6.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.73012e08, 3.55331e09], 1e-2, 1)
ci = analysis6.getResult().getConfidenceInterval()
ott.assert_almost_equal(ci.getLowerBound(), [7.51362e08, 3.46709e09], 1e-2, 1.0)
ott.assert_almost_equal(ci.getUpperBound(), [7.94661e08, 3.63953e09], 1e-2, 1.0)

# - check calibrated input order
analysis7 = persalys.CalibrationAnalysis("myAnalysis7", observations)
analysis7.setCalibratedInputs(
    ["C", "R"], ot.Dirac([2500e6, 700e6]), ["gam", "fakeIn"], [7.0, 0.0]
)
analysis7.run()
thetaMAP = analysis7.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [3.55331e09, 7.73012e08], 1e-2, 1)
ci = analysis7.getResult().getConfidenceInterval()
ott.assert_almost_equal(ci.getLowerBound(), [3.46709e09, 7.51362e08], 1e-2, 1.0)
ott.assert_almost_equal(ci.getUpperBound(), [3.63953e09, 7.94661e08], 1e-2, 1.0)

# - check observed input order
strainObs2 = ot.Normal().getSample(nbObs)
strainObs2.stack(strainObs)
strainObs2.setDescription(["fakeIn", "strain"])

observations3 = persalys.Observations("obs3", model, strainObs2, stressObs)

analysis8 = persalys.CalibrationAnalysis("myAnalysis8", observations3)
analysis8.setCalibratedInputs(["R", "C"], ot.Dirac([700e6, 2500e6]), ["gam"], [7.0])
analysis8.run()
thetaMAP = analysis8.getResult().getCalibrationResult().getParameterMAP()
ott.assert_almost_equal(thetaMAP, [7.73012e08, 3.55331e09], 1e-2, 1)
ci = analysis8.getResult().getConfidenceInterval()
ott.assert_almost_equal(ci.getLowerBound(), [7.57781e08, 3.49265e09], 1e-2, 1.0)
ott.assert_almost_equal(ci.getUpperBound(), [7.88243e08, 3.61397e09], 1e-2, 1.0)

# - check valid configurations do not raise
analysis6.setCalibratedInputs(
    ["R", "C"], ot.Dirac([700e6, 2400e6]), ["gam", "fakeIn"], [7.0, 0.0]
)
analysis6.setCalibratedInputs(
    ["R", "C", "fakeIn"], ot.Dirac([700e6, 2400e6, 4.0]), ["gam"], [7.0]
)
# - check invalid configurations raise
with ott.assert_raises(Exception):
    analysis6.setCalibratedInputs(
        ["R", "C"], ot.Dirac([700e6, 2400e6, 4.0]), ["gam", "C"], [7.0, 1e9]
    )
with ott.assert_raises(Exception):
    analysis6.setCalibratedInputs(["R", "C"], ot.Normal(3), ["gam"], [7.0])

# - a calibrated model cannot be exported before the analysis has run
with ott.assert_raises(Exception):
    persalys.CalibrationAnalysis("notRun", observations).getCalibratedModel()

# script
script = myStudy.getPythonScript()
exec(script)
