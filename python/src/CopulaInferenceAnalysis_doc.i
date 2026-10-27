%feature("docstring") PERSALYS::CopulaInferenceAnalysis
"Perform a dependence inference analysis.

Parameters
----------
name : str
    Name
design : :class:`~persalys.DesignOfExperiment`
    Design of experiments

Examples
--------
Create the model:

>>> import openturns as ot
>>> import persalys
>>> filename = 'data.csv'
>>> ot.RandomGenerator.SetSeed(0)
>>> sample = ot.Normal(3).getSample(100)
>>> sample.exportToCSVFile(filename)
>>> importedDataset = persalys.ImportedDataset(filename, [0, 1, 2])
>>> model = persalys.DataModel('myDataModel', importedDataset)

Create the dependence inference analysis:

>>> analysis = persalys.CopulaInferenceAnalysis('analysis', model)
>>> analysis.run()

Get the result:

>>> result = analysis.getResult()
>>> resultForSet = result.getCopulaInferenceSetResultCollection()"

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::CopulaInferenceAnalysis::getDistributionsFactories
"Get the sequence of distributions to test for a set of variables.

Parameters
----------
variables : sequence of str
    Names of the variables

Returns
-------
factories : sequence of :py:class:`openturns.DistributionFactory`
    Distributions to test for the given set of variables"

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::CopulaInferenceAnalysis::setDistributionsFactories
"Set the sequence of distributions to test for a set of variables.

Parameters
----------
variables : sequence of str
    Names of the variables
factories : sequence of :py:class:`openturns.DistributionFactory`
    Distributions to test"

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::CopulaInferenceAnalysis::getLevel
R"RAW(Level accessor.

Returns
-------
level : float, :math:`0 < {\rm level} < 1`, optional
    The risk of committing a Type I error, that is an incorrect rejection of a true
    null hypothesis)RAW"

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::CopulaInferenceAnalysis::setLevel
R"RAW(Level accessor.

Parameters
----------
level : float, :math:`0 < {\rm level} < 1`, optional
    The risk of committing a Type I error, that is an incorrect rejection of a true
    null hypothesis)RAW"

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::CopulaInferenceAnalysis::getResult
"Result accessor.

Returns
-------
result : :class:`~persalys.CopulaInferenceResult`
    Result."

