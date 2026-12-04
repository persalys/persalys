%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis
"Perform the multi-objective optimization analysis of a model.

Parameters
----------
name : str
    Name
physicalModel : :class:`~persalys.PhysicalModel`
    Physical model
solverName : str
    Optimization algorithm name (optional). Use :func:`GetSolverNames()` to list available names.

Examples
--------
>>> import openturns as ot
>>> import persalys

Create the model:

>>> X0 = persalys.Input('X0', 0)
>>> X1 = persalys.Input('X1', 0)
>>> Y0 = persalys.Output('Y0')
>>> Y1 = persalys.Output('Y1')
>>> bounds = ot.Interval([0.0, 0.0], [5.0, 5.0])
>>> model = persalys.SymbolicPhysicalModel('aModelPhys', [X0, X1], [Y0, Y1], ['X0', 'var g := 1.0 + 9.0 * (X0 + X1); g * (1.0 - sqrt(X0 / g))'])

Create the analysis:

>>> analysis = persalys.MultiObjectiveOptimizationAnalysis('anAnalysis', model, 'nsga2')
>>> analysis.setInterestVariables(['Y0', 'Y1'])
>>> analysis.setBounds(bounds)
>>> analysis.setPopulationSize(50)
>>> analysis.setGenerationNumber(10)
>>> analysis.setVariableInputs(['X0', 'X1'])
>>> analysis.run() # doctest: +SKIP

Get the result:

>>> result = analysis.getResult() # doctest: +SKIP
>>> finalPop = result.getFinalPop() # doctest: +SKIP
>>> fronts = result.getFronts() # doctest: +SKIP"


// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::getGenerationNumber
"Accessor to the number of generations.

Returns
-------
generationNumber : int
    number of generations for the evolving algorithm."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::setGenerationNumber
"Accessor to the number of generations.

Parameters
----------
generationNumber : int
    number of generations for the evolving algorithm."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::getSeed
"Accessor to random generator seed.

Returns
-------
seed : int
    random generator seed for the evolving algorithm."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::setSeed
"Accessor to random generator seed.

Parameters
----------
seed : int
    random generator seed for the evolving algorithm."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::getBlockSize
"Accessor to the block size.

Returns
-------
blockSize : int
    Maximum number of samples queued for evaluation."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::setBlockSize
"Accessor to the block size.

Parameters
----------
blockSize : int
    Maximum number of samples queued for evaluation."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::getPopulationSize
"Accessor to popSize.

Returns
-------
popSize : int
    Initial population sample size."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::setPopulationSize
"Accessor to popSize.

Parameters
----------
popSize : int
    Initial population sample size."

// ---------------------------------------------------------------------

%feature("docstring") PERSALYS::MultiObjectiveOptimizationAnalysis::getResult
"Accessor to result.

Returns
-------
result : :class:`~persalys.MultiObjectiveOptimizationAnalysisResult`
    multi-objective analysis result."
