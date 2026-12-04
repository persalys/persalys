.. _deterministic_analyses:

====================================
User manual - Deterministic analyses
====================================

The interface allows the user to launch the following types of deterministic analysis:
  - Designs of experiments for model evaluations on a set of input values
  - Model evaluations
  - Screening
  - Optimization

.. _deterministicStudy:

1- Designs of experiments
=========================

The user may defined a set of input values and then evaluate output variable at these points.

1-1 Design of experiments creation
''''''''''''''''''''''''''''''''''

Create a new design of experiment through:
  - The **Design of experiments** item in the context menu of the relevant model in the study tree
    (item **Definition** and item **Probabilistic model** if it exists)

    .. image:: /user_manual/graphical_interface/physical_model/physicalModelDefinitionContextMenu.png
        :align: center

  - The **Design of experiments creation** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/deterministicBoxes.png
        :align: center

  - The **New design of experiments** item in the context menu of the **Designs of experiments** item

    .. image:: /user_manual/graphical_interface/deterministic_analysis/doe_contextMenu.png
        :align: center

.. _doeinputwizard:

In the resulting window, the user has to choose between three types of design prior to
click on the **Continue** button:

  - Full factorial design
  - Probabilistic design
  - Imported design

.. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperiment.png
    :align: center

If the model does not contain stochastic input variables the **Probabilistic** item is disabled.

1-1-1 Deterministic design
~~~~~~~~~~~~~~~~~~~~~~~~~~
.. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentDeterministic.png
    :align: center

This window enables to create a points grid by regularly discretizing a pavement with the number of
points specified in each direction.

The table lists all the input variables of the physical model.
The user can choose the ones which vary and the ones which are fixed.
A variable is fixed when the corresponding row is unselected (default: all variables
are unselected and the grid contains only one point).

- **Fixed input variables**:
  The user can define the value of the variable (default: value in
  the physical model definition). The values are expected to be floating points or integer.

- **Varying input variables**:
  The user has to define the lower and upper bound for the variable. The values
  of the variable will be regularly spaced between the bounds. The bounds are always points of the grid.

  The number of values is defined in the sixth column.
  The combo boxes of the fifth column have two items **Levels=** (default) and **Delta=**.

  - **Levels**: the user gives the number of points (default: 2).

  - **Delta**: the user gives the space between two points (default: (upper bound - lower bound)).


1-1-2 Probabilistic design
~~~~~~~~~~~~~~~~~~~~~~~~~~
Define a probabilistic model to make this option available.

.. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentProba.png
    :align: center

If stochastic input variables are present in the model, the **Probabilistic** item can be
selected in the **Input Sample definition** window. Then the next window allows one to specify:

  - the type of the design: LHS (Latin Hyper Cube), Monte Carlo, Quasi-Monte Carlo.
    If input variables are correlated, LHS design is not available
  - the size of the design of experiments
  - the seed of the random generator (default: 0, positive integer expected)

1-1-3 Import data
~~~~~~~~~~~~~~~~~

.. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentImport.png
    :align: center

The user can also import a design of experiments, from an external
file. It is then necessary to set the link between the columns of the
imported design and the input (and optionally output) variables of the
physical model, by clicking on the column name (default : first column
for the first input variable, second column for the second input
variable, etc...).

Use case:
"""""""""

The user wants to use an already evaluated design of experiments in a
csv file, knows the input variables distribution and wants to evaluate
the polynomial chaos coefficients. The method is as follows:
- create and empty model (for example symbolic)

- define the input and output variables

- create a probabilistic model and define the input distribution

- create an imported design of experiment

- the resulting metamodel will use probabilistic model distributions parameters

.. _doeinputwindow:

1-1-4 Design of experiments: input sample
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

When the input sample is defined, a new element appears in the study
tree, below **Designs of experiments**.

Its context menu has the following actions:
  - **Rename**: Rename the design of experiments
  - **Modify**: Reopen the setting window to change the design of experiments parameters
    (modify the inputs values leads to remove the output values from the design of experiments)
  - **Export data**: Export the design of experiments into a file
  - **Evaluate**: Open a setting window to evaluate the model at the input points
    (if the design of experiments contains already output values, this item is disabled)
  - **Remove**: Remove the design of experiments from the study

A new window also appears:

.. image:: /user_manual/graphical_interface/deterministic_analysis/doe_inputWindow.png
    :align: center

The window shows numerous tabs, some of which are interactively linked (**Table**,
**Parallel coordinates plot**, **Plot matrix** and **Scatter plot** tabs):
when the user selects points on one of these representations, the same points are
automatically selected in the other tabs.

- The **Summary** tab describes the input sample: sample size,
  minimum/maximum values of the selected variable (left column)

- The **Dependence** tab displays the `Spearman's matrix <http://openturns.github.io/openturns/latest/theory/data_analysis/spearman_coefficient.html>`_ estimate.

    - The cells are colored according to the value of the Spearman's coefficient.
    - Its context menu allows one to export the table in a CSV file or as a PNG image.
    - Select cells and Press Ctrl+C to copy values in the clipboard

  .. image:: /user_manual/graphical_interface/deterministic_analysis/inDOE_dependence.png
      :align: center

- The **Table** tab contains all the points of the input sample. The table can be exported (**Export** button).

  - Table interactivity:
      - Left-click (optional: + Ctrl) on lines to select them
      - Left-click on column header to sort values in ascending or descending order
      - Left-click on a column header and drag it in another place to change columns order

    .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentTableX.png
        :align: center

- The **Parallel coordinates plot** tab displays all the points of the input sample.

  - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Left-click on columns to select curves (multiple selection possible)

  .. image:: /user_manual/graphical_interface/deterministic_analysis/inDOE_cobweb.png
      :align: center

- The **Plot matrix** tab: histograms of the distribution of each variable (diagonal) and
  scatter plots between each couple of input variables (off-diagonal).

  - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Right-click to select points
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/inDOE_plotMatrix.png
      :align: center

- The **Scatter plots** tab displays the scatter plot of two parameters.

  - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
    select the variables to plot on X-axis and Y-axis (default: first versus second input)
  - Graph interactivity:
      - Right-click to select points
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/inDOE_scatterPlot.png
      :align: center

- The **Parameters** tab lists the design parameters.

1-2 Design of experiments: evaluation
'''''''''''''''''''''''''''''''''''''

New design of experiments can be evaluated through:
  - the **Evaluate** item in the context menu of the relevant design in the study tree

    .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentContextMenu.png
        :align: center

  - the **Design of experiments evaluation** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/doeEvalBox.png
        :align: center

.. _doeevalwizard:

1-2-1 Definition
~~~~~~~~~~~~~~~~

When a design of experiments evaluation is required, a window appears, in order to set up:
  - the output variables of interest: at least one must be selected to validate the window
  - the block size: defines the maximum number of samples queued for evaluation by the physical model,
    regardless if the latter supports parallel evaluation or not.

    Actual parallelization of the evaluations of the same block also depends on the type of the physical model;
    for example the **Python** model allows for parallel evaluations depending on its allocated process number setting.
    In that case it would usually be set to match the process number, but other use-cases are possible.

    Default is 1.

    Note that progress reports or analysis stopping event check happen at the completion of a block,
    so larger block sizes will trigger updates less frequently.

    More generally outside of the context of design of experiments evaluation,
    some of the analysis do not support block evaluations like some optimization algorithms,
    in that case evaluations may be submitted one by one (preventing to benefit from parallelization),
    or submitted by arbitrary block size for example when evaluating finite difference gradients.

  .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentEvaluationWizard.png
      :align: center

If the window is required by clicking on the box of the model diagram,
it lists all the designs of experiments of the model in the combo box of the
**Design of experiments** section.

1-2-2 Launch
~~~~~~~~~~~~~

When the **Design of experiment: Evaluation** window is validated, a new element **Evaluation** appears
in the study tree, below the relevant design of experiments item.

Its context menu has the following actions:
  - **Modify**: Reopen the setting window to change the evaluation parameters;
  - **Metamodel**: Create a new metamodel.

This item is associated with a window showing the parameter list, a progress bar
and Run/Stop buttons to launch or stop the analysis.

The Stop button will request the analysis to stop cleanly after the completion of the evaluation of the current block.

In case of a **Python** or **Coupling** physical model with cluster mode enabled,
the **Detach** button allows to continue evaluating the current block of simulations offline.

To continue the analysis (after eventually having saved/reloaded for another session), press the **Run** button again.
Meanwhile, if the evaluations of the current block have finished, the analysis should update to the next block.
In this cases one may want to set the block size to the total number of simulations
so that the analysis not only completes the current block but all simulations when you reconnect.

.. image:: /user_manual/graphical_interface/deterministic_analysis/detach1.png
    :align: center

.. image:: /user_manual/graphical_interface/deterministic_analysis/detach2.png
    :align: center

.. _doeevalresult:

1-2-3 Results
~~~~~~~~~~~~~

When the analysis is finished or stopped, the following window appears.

.. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentMinMax.png
    :align: center

The window shows numerous tabs, some of which are interactively linked (**Table**,
**Parallel coordinates plot**, **Plot matrix** and **Scatter plot** tabs):
when the user selects points on one of these representations, the same points are
automatically selected in the other tabs.

- The **Summary** tab summarizes the results of the design, for a selected variable (left column):
  sample size, number of inputs, minimum/maximum values, input values at
  the extrema of the outputs, moments estimates and empirical quantiles.
  For Monte Carlo designs, the moments estimates also display the mean
  confidence intervals.

- The **PDF/CDF** tab presents the PDF/CDF of the variables
  together with a `kernel smoothing <http://openturns.github.io/openturns/latest/theory/data_analysis/kernel_smoothing.html>`_ representation.

  - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
    select the graphic type: PDF (default) or CDF
  - Graph interactivity:
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/doePDF.png
        :align: center

- The **Box plots** tab presents the `box plot <https://commons.wikimedia.org/w/index.php?curid=14524285>`_
  of the variables.
  They are rescaled for each variable (:math:`x`), using mean (:math:`\mu`) and standard deviation (:math:`\sigma`): :math:`y = (x - \mu)/\sigma`

  - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

    .. image:: /user_manual/graphical_interface/deterministic_analysis/doeBoxPlot.png
        :align: center

- The **Dependence** tab displays the `Spearman's matrix <http://openturns.github.io/openturns/latest/theory/data_analysis/spearman_coefficient.html>`_ estimate.

    - The cells are colored according to the value of the Spearman's coefficient.
    - Its context menu allows one to export the table in a CSV file or as a PNG image.
    - Select cells and Press Ctrl+C to copy values in the clipboard

  .. image:: /user_manual/graphical_interface/deterministic_analysis/doe_dependence.png
      :align: center

- The **Table** tab shows the input/output samples and additional tabs, if some points
  failed or were not evaluated (see below). The table can be exported (**Export** button).

  - Table interactivity:
      - Left-click (optional: + Ctrl) on lines to select them
      - Left-click on column header to sort values in ascending or descending order
      - Left-click on a column header and drag it in another place to change columns order

  .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentTable.png
      :align: center

- The **Parallel coordinates plot** tab displays all the points of the design of experiments.

  - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Left-click on columns to select curves (multiple selection possible)

  .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentCobweb.png
      :align: center

- The **Plot matrix** tab: histograms of the distribution of each variable (diagonal) and
  scatter plots between each couple of input/output variables (off-diagonal).

  - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Right-click to select points
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentPlotMatrix.png
      :align: center

- The **Scatter plots** tab displays the scatter plot of two parameters.

  - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
    select the variables to plot on X-axis and Y-axis (default: first output versus first input)
  - Graph interactivity:
      - Right-click to select points
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentScatter.png
      :align: center

- The **Parameters** tab lists the evaluation parameters.

    .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentParameters.png
        :align: center

- The **Model** tab shows the model content used to perform the analysis.

Particular situations:
  - In some cases, points can fail (i.e. division by zero):
    the **Table** tab will then show additional tabs:

    .. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentTableIfFailedPoints.png
        :align: center

    - The **Table** tab shows the input/output samples

      - Table interactivity:
          - Left-click (optional: + Ctrl) on lines to select them
          - Left-click on column header to sort values in ascending or descending order
          - Left-click on a column header and drag it in another place to change columns order

    - The **Failed points** tab shows all the failed input points
    - The **Parallel coordinates plot** tab displays all the input points. The status
      of each point is shown in the last column **Status** (failed points=0; evaluated points=1).

      - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
      - Graph interactivity:
          - Left-click on columns to select curves (multiple selection possible)

      .. image:: /user_manual/graphical_interface/deterministic_analysis/failedPointsCobweb.png
          :align: center

      On the figure above, the failed values are due to null values
      for the *Ks* input variable.

    - The **Scatter plot** tab displays the scatter plot of two parameters (default: first
      versus second input), with failed points in red and evaluated points in green.

      - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
        select the variables to plot on X-axis and Y-axis (default: first output versus first input)
      - Graph interactivity:
          - Right-click to select points
          - Left-click to translate the graph
          - Mouse wheel up/down to zoom in/zoom out

      .. image:: /user_manual/graphical_interface/deterministic_analysis/failedPointsScatter.png
          :align: center

      On the figure above, the failed values are due to null values
      for the *Ks* input variable.

  - Some points can also end up not being evaluated (i.e. interrupted analysis). The **Table**
    tab then displays informative tabs about these points:

    - The list of these points in the **Non-evaluated points** tab
    - The position of these points (non-evaluated points in blue and evaluated ones in green)
      in the **Scatter plot** tab (default: first vs second input plot).
      Graph parameters can be set up in the :ref:`Graph settings <secondgraphsettings>` window.

      .. image:: /user_manual/graphical_interface/deterministic_analysis/notEvaluatedPointsScatter.png
          :align: center

.. _modelEvaluation:

2- Model evaluation
===================

The user may evaluate the physical model for defined input values.

Create a new model evaluation through:
  - The **Definition** item in the context menu of the relevant model in the study tree

    .. image:: /user_manual/graphical_interface/physical_model/physicalModelDefinitionContextMenu.png
        :align: center

  - The **Model evaluation** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/deterministicBoxes.png
        :align: center

  - The **New evaluation** item in the context menu of the **Evaluation** section

    .. image:: /user_manual/graphical_interface/deterministic_analysis/evaluation_contextMenu.png
        :align: center

.. _vectmodelevalwizard:

2-1 Definition
''''''''''''''

.. image:: /user_manual/graphical_interface/deterministic_analysis/modelEvaluation.png
    :align: center

When an evaluation is required, a window appears, in order to set up:
  - The outputs of interest (**Select outputs** - default: all outputs are evaluated).
    At least one variable must be selected to validate the window.
  - The value of the input variables (default: value in the physical model definition).
    The values are expected to be floating points or integer.

2-2 Launch
'''''''''''

When the **Model Evaluation** window is validated, a new element appears in the study
tree, below **Evaluation**.

Its context menu has the following actions:
  - **Rename**: Rename the analysis
  - **Modify**: Reopen the setting window to change the analysis parameters
  - **Remove**: Remove the analysis from the study

This item is associated with a window showing the parameter list, a
progress bar and Run/Stop buttons, to launch or stop the analysis.

.. image:: /user_manual/graphical_interface/deterministic_analysis/evaluationWindow.png
    :align: center

.. _modelevalresult:

2-3 Results
'''''''''''

When the evaluation is finished, a result window appears. It gathers the coordinates of
the evaluation point and the corresponding output values.

.. image:: /user_manual/graphical_interface/deterministic_analysis/modelEvaluationResults.png
    :align: center

3- Morris Screening
===================

The interface proposes one method of screening, the `Morris method <http://openturns.github.io/otmorris/master/user_manual/user_manual.html>`_.

New morris analysis can be created thanks to:
  - the **Morris** item in the context menu of the relevant model in the study tree

    .. image:: /user_manual/graphical_interface/physical_model/physicalModelDefinitionContextMenu.png
        :align: center

  - the **Morris** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/deterministicBoxes.png
        :align: center

  - the **New Analysis** item in the context menu of the **Morris** sections

.. _screeningwizard:

3-1 Definition
''''''''''''''

When the analysis is required, the following window appears, in order to set up:
  - The outputs of interest (**Select outputs** - default: all outputs are analyzed)
  - The screening **Method** (only the Morris method is available for now)

.. image:: /user_manual/graphical_interface/deterministic_analysis/morrisWizard_FirstPage.png
    :align: center


The next window enables the user to define the lower and upper bounds of each variable.
The values of the variables will be regularly spaced between these bounds.

.. image:: /user_manual/graphical_interface/deterministic_analysis/morrisWizard_secondPage.png
    :align: center

In the third window (**Morris Parameters**), the user can set up:
  - The number of trajectories (default:10; integer expected)
  - The level to define a regular grid (default: 5; integer expected)
  - **Advanced Parameters** (default: hidden): the seed of the random generator (default: 0,
    positive integer expected)

.. image:: /user_manual/graphical_interface/deterministic_analysis/morrisWizard_thirdPage.png
    :align: center


3-2 Launch
''''''''''''''

When the **Screening analysis** window is validated, a new element appears in
the study tree, below **Screening**.

Its context menu has the following actions:
  - **Rename**: Rename the analysis
  - **Modify**: Reopen the setting window to change the analysis parameters
  - **Remove**: Remove the analysis from the study

This item is associated with a window showing the parameter list, a
progress bar and Run/Stop buttons, to launch or stop the analysis.

.. image:: /user_manual/graphical_interface/deterministic_analysis/morrisWindow.png
    :align: center

.. _morrisresult:

3-3 Results
''''''''''''''

When the analysis is finished or stopped, a result window appears.

.. image:: /user_manual/graphical_interface/deterministic_analysis/morrisResultWindow.png
    :align: center

On the left of the result window, the **Outputs** section allows the user to select the result to display.

The results window gathers several tabs:

- The **Elementary effects** tab presents for a selected output (left column):
  a table with the effects of each input variable and the mean of the absolute value (:math:`\mu*`),
  the standard deviation (:math:`\sigma`) and the mean (:math:`\mu`) of the elementary effects.
  These values are plotted in the graphs :math:`(\mu*, \sigma)` and :math:`(\mu*, \mu)`.

  .. image:: /user_manual/graphical_interface/deterministic_analysis/morrisGraph.png
      :align: center

  The types of effects are determined automatically according to two criteria
  modeled by two lines in the graph :math:`(\mu*, \sigma)`:

  - the green vertical dotted line, called *No effect boundary* is defined by:

    :math:`\mu_b* = \frac{max(\mu_i*) - min(\mu_i*)}{2}`, (with :math:`i` in :math:`[0, N]` and :math:`N` the number of inputs).

    It separates the variables into two groups:
      - the variables which have no effect (:math:`\mu_i < \mu_b*`)
      - the variables which have an effect (:math:`\mu_i < \mu_b*`)

    This boundary :math:`\mu_b*` can be changed by the user by moving the slider below the plot.

  - the blue dotted line, called 'cv = 0.5' is defined by: :math:`cv = \frac{\sigma_i}{\mu_i*} = 0.5`.

    It separates the variables into two groups:
        - the variables which have a linear effect (:math:`\frac{\sigma_i}{\mu_i*} <= 0.5`)
        - the variables which have a non-linear effect or interaction (:math:`\frac{\sigma_i}{\mu_i*} > 0.5`)

  - On the graph :math:`(\mu*, \mu)`, the blue lines separate the variables into two groups:
      - the monotonic variables (:math:`|\mu_i| \simeq \mu_i*`)
      - the non-monotonic variables (:math:`|\mu_i| < \mu_i*`)

    The sign of :math:`\mu_i` gives the direction of the effect.

  By default, in the table, the variables with no effect are unselected.

  The user can de/select variables manually by:
      - changing the state of the check button associated with the variable in the table
      - de/selecting points in the graphs (select points with a
        right-click drag and drop rectangle, then click on de/select
        button of the context menu which appears).

  .. image:: /user_manual/graphical_interface/deterministic_analysis/morrisGraph_selection.png
      :align: center

  The selection of the influential variables is saved. This result can be used in
  the probabilistic model definition window to transform the non-influential
  stochastic variables into deterministic variables.

- The **Table** tab shows the sample generated by the Morris method and the resulting output values.

  - Table interactivity:
      - Left-click (optional: + Ctrl) on lines to select them
      - Left-click on column header to sort values in ascending or descending order
      - Left-click on a column header and drag it in another place to change columns order

- The **Parallel coordinates plot** tab displays the sample.

  - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Left-click on columns to select curves (multiple selection possible)

  .. image:: /user_manual/graphical_interface/deterministic_analysis/morrisCobweb.png
      :align: center

- The **Plot matrix** tab: histograms of the distribution of each variable (diagonal) and
  scatter plots between each couple of input/output variables (off-diagonal).

  - Use the :ref:`Graph settings <firstgraphsettings>` window to set up graphical parameters.
  - Graph interactivity:
      - Right-click to select points
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/morrisPlotMatrix.png
      :align: center

- The **Scatter plots** tab displays the scatter plot of two parameters.

  - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
    select the variables to plot on X-axis and Y-axis (default: first output versus first input)
  - Graph interactivity:
      - Right-click to select points
      - Left-click to translate the graph
      - Mouse wheel up/down to zoom in/zoom out

    .. image:: /user_manual/graphical_interface/deterministic_analysis/morrisScatter.png
        :align: center

- The **Parameters** tab reminds the user of all the parameters values used to perform the analysis.

- The **Model** tab shows the model content used to perform the analysis.

.. _morrisresultwizard:

3-4 Use results
''''''''''''''''''

In the :ref:`probabilistic model <probaModel>` definition window, click on the button **Import Morris result**
placed below the table.

.. image:: /user_manual/graphical_interface/deterministic_analysis/probaModelBefore.png
    :align: center

The following window appears (only if a result exists). Variables must
be checked in the Morris ananlysis result window so they can be used
in the probabilistic model definition:

.. image:: /user_manual/graphical_interface/deterministic_analysis/morrisResultWizard.png
    :align: center

Select the suitable result and click on the **Finish** button.
The probabilistic model is modified as follows:

.. image:: /user_manual/graphical_interface/deterministic_analysis/probaModelAfter.png
    :align: center

Of course loading a result while all the input variables are already deterministic will not work...

4- Optimization
===============

The user may `optimize <http://openturns.github.io/openturns/latest/theory/numerical_methods/optimization_algorithm.html>`_ the physical model.

New model optimization can be created through:
  - the **Optimization** item in the context menu of the relevant model in the study tree

    .. image:: /user_manual/graphical_interface/physical_model/physicalModelDefinitionContextMenu.png
        :align: center

  - the **Optimization** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/deterministicBoxes.png
        :align: center

  - the **New Analysis** context menu of the **Optimization** section

.. _optimizationwizard:

4-1 Definition
''''''''''''''

When this analysis is requested, the following window appears:
  - *First column*: Select the inputs which will vary by checking off the corresponding line
    (default: all inputs vary)
    At least one input must vary.
  - *Second column*: description of the variables (defined in the model)
  - *Third column*: Define the starting point of the optimization
    (default: value in the physical model definition)
  - *Fourth and Fifth columns*: Define the bounds of the variable
    inputs.  The lower bound must be less than the upper bound.  Check
    off/uncheck a cell to make the bound finite/infinite. This will
    condition the list of proposed algorithms on the next page The
    interval must contain the initial value (third column).

.. image:: /user_manual/graphical_interface/deterministic_analysis/optimizationWizardSecondPage.png
    :align: center

In next window, one can set up:
  - The output of interest (**Select output** - default: the first
    output is analyzed). Only one output must be selected.
  - The method of optimizations are listed in the table
    below. Proposed algorithms are given by OpenTURNS depending on
    which optional libraries are installed. The user can filter the
    list according to the desired algorithm property (Locality and use
    of derivative information). The default algorithm will change
    based on this selection according to this:

========================================= ===================
  Case	                                  Default algorithm
========================================= ===================
No bounds, no derivative, local           Cobyla
No bounds, no derivative, global          Impossible
No bounds, with derivative, local         LD_LBFGS
No bounds, with derivative, global        Impossible
With bounds, no derivative, local         Cobyla
With bounds, no derivative, global        GN_MLSL
With bounds, with derivative, local       LD_LBFGS
With bounds, with derivative, global      GD_MLSL
========================================= ===================


.. image:: /user_manual/graphical_interface/deterministic_analysis/optimizationWizardFirstPage.png
    :align: center

The values of the table are expected to be floating points or integer.

When a rule is not respected:
  - the input name is colored in red
  - an error message appears when clicking on the **Continue** button
  - it is impossible to go to the next page

In the third window set up:
  - the type of the optimization: Minimization or Maximization (default: Minimization)
  - the stopping criteria:
      - the maximum number of function evaluations (default: 100, positive integer expected)
      - the errors: absolute, relative, residual and constraint errors (default: 1e-5, positive float expected)

.. image:: /user_manual/graphical_interface/deterministic_analysis/optimizationWizardThirdPage.png
    :align: center


4-2 Launch
''''''''''

When the **Optimization** window is validated, a new element appears in the study tree, below
**Optimization**.

Its context menu has the following actions:
  - **Rename**: Rename the analysis
  - **Modify**: Reopen the setting window to change the analysis parameters
  - **Remove**: Remove the analysis

This item is associated with a window showing the parameter list, a
progress bar and Run/Stop buttons, to launch or stop the analysis.

.. image:: /user_manual/graphical_interface/deterministic_analysis/optimizationWindow.png
    :align: center

Click on the **Start** button to launch the analysis.


.. _optimresult:

4-3 Results
'''''''''''

When the analysis is finished, a result window appears.

.. image:: /user_manual/graphical_interface/deterministic_analysis/optimizationResultWindow.png
    :align: center

The results window gathers the following tabs:

- The **Result** tab includes:
    - The optimal point
    - The optimization stopping criteria value:
        - The number of function evaluations;
        - The errors: absolute, relative, residual and constraint errors.

- The **Convergence** tab includes:
    - The optimal value convergence graph
    - The convergence graph of the errors

    - Graph interactivity:
        - Left-click to translate the graph
        - Mouse wheel up/down to zoom in/zoom out

  .. image:: /user_manual/graphical_interface/deterministic_analysis/optimizationResultWindowConvergence.png
      :align: center

- The **Parameters** tab reminds the user of all the parameters values to perform the analysis.

- The **Model** tab shows the model content used to perform the analysis.

5- Multi-objective Optimization
===============================

The user may optimize simultaneously several physical model outputs.

New model multi-objective optimization can be created through:
  - the **Multi-objective optimization** item in the context menu of the relevant model in the study tree

    .. image:: /user_manual/graphical_interface/physical_model/physicalModelDefinitionContextMenu.png
        :align: center

  - the **Multi-objective optimization** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/deterministicBoxes.png
        :align: center

  - the **New Analysis** context menu of the **Multi-objective optimization** section

.. _mooptimizationwizard:

5-1 Definition
''''''''''''''

When this analysis is requested, the following window appears:
  - The outputs of interest (**Select outputs** - defaults to selected
    outputs from the physical model window). At least
    two outputs must be selected.
  - The method of optimizations are listed in the table
    below. Proposed algorithms are from pagmo library and given by
    OpenTURNS

.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationWizardFirstPage.png
    :align: center

In next window, one can set up the type of the optimization:
Minimization or Maximization (default: Minimization) for each of the
output of interest.


.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationWizardSecondPage.png
    :align: center

In next window, one can optionally set up the constraints associated
to the optimization problem outputs.

- First column: the output of interest that needs to be constrained.

- Second column: the operator type (<,>,=)

- Third column: the threshold the constraint must respect (must be a floating point value)


Constraints can be added/removed using the **Add/Remove**
buttons. Removing a specific constraint can be done by first selecting
the corresponding line then clicking the remove button.

.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationWizardThirdPage.png
    :align: center

In next window, the user can specify the bounds and/or fixed values
for input variables. The bounds will define the algorithm initial
population and evolution domain. If a variable must not evolve and
remain constant, deselect it and specify its value.

- *First column*: input variables, uncheck the box if the input must
  remain constant.

- *Second column*: variable description, as specified during the model
  definition stage

- *Third column*: fixed value for constant variables. The cell is
  disabled if the variable is checked

- *Fourth and Fifth columns*: define the bounds of the variable
  inputs. The lower bound must be less than the upper bound. The cells
  are disabled if the variable are unchecked.


.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationWizardFourthPage.png
    :align: center

In the fifth and last window, the user can specify the evolutive algorithm parameters.

  - Number of generations (or number of evolution steps)

  - Initial population size (number of points in each evolution step)

  - Random generator seed.

.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationWizardFifthPage.png
    :align: center


5-2 Launch
''''''''''

When the **Multi-objective optimization** window is validated, a new element appears in the study tree, below
**Multi-objective optimization**.

Its context menu has the following actions:
  - **Rename**: Rename the analysis
  - **Modify**: Reopen the setting window to change the analysis parameters
  - **Remove**: Remove the analysis

This item is associated with a window showing the parameter list, a
progress bar and Run/Stop buttons, to launch or stop the analysis.

.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationWindow.png
    :align: center

Click on the **Start** button to launch the analysis.


.. _mooptimresult:

5-3 Results
'''''''''''

When the analysis is finished, a result window appears.

.. image:: /user_manual/graphical_interface/deterministic_analysis/mooptimizationResultWindow.png
    :align: center

The results window gathers the following tabs:

- The **Result** tab includes:

  - The pareto fronts plot.

    - Up to twelve fronts are represented in a different color in a 2D
      plane. The first front (front0) contains the best candidates
      according to the objectives.

    - Use the :ref:`Graph settings <secondgraphsettings>` window to
      set up graphical parameters and select the variables to plot on
      X-axis and Y-axis (default: first versus second input)

    - Graph interactivity:

      - click on a legend item to show/hide the corresponding front

      - Left-click to translate the graph

      - Mouse wheel up/down to zoom in/zoom out

    - The final population table

      - Data points obtained once the evolution is completed. An
        additional column specifies the pareto front index the point
        belongs to.


- The **Parameters** tab reminds the user of all the parameters values to perform the analysis.

- The **Model** tab shows the model content used to perform the analysis.


6- Observations
===============

To perform a calibration analysis, define first observations for at least one output and one input.

.. _observationwizard:

6-1 Definition
''''''''''''''

.. image:: /user_manual/graphical_interface/deterministic_analysis/designOfExperimentImport.png
    :align: center

Import a data file. Then set the link between columns of the imported data
and variables of the physical model by clicking on the column name (default : first column for the first input
variable, second column for the first output variable).
Define observations for at least one output and one input.

.. _observationwindow:

6-2 Results
'''''''''''

When the sample is defined, a new element appears in the study tree, below **Calibration**.
This item is associated with a window showing a table of the observation values.

.. image:: /user_manual/graphical_interface/deterministic_analysis/observations_window.png
    :align: center


7- Calibration
===============

The interface proposes to `calibrate <http://openturns.github.io/openturns/latest/theory/data_analysis/code_calibration.html>`_ the physical model.

New model calibration can be created through:
  - the **Calibration** item in the context menu of the relevant Observations in the study tree

    .. image:: /user_manual/graphical_interface/deterministic_analysis/observations_contextMenu.png
        :align: center

  - the **Calibration** box of the model diagram

    .. image:: /user_manual/graphical_interface/deterministic_analysis/obs_calibration_boxes.png
        :align: center

  - the **New Analysis** context menu of the **Calibration** section

.. _calibrationwizard:

7-1 Definition
''''''''''''''

When this analysis is required, the following window appears, in order to set up:
  - The observations of interest
  - The method: `Linear least squares <http://openturns.github.io/openturns/latest/theory/data_analysis/code_calibration.html#linear-least-squares>`_ (default),
    `Non linear least squares <http://openturns.github.io/openturns/latest/theory/data_analysis/code_calibration.html#non-linear-least-squares>`_,
    `Linear Gaussian <http://openturns.github.io/openturns/latest/theory/data_analysis/gaussian_calibration.html#linear-gaussian-calibration-bayesian-blue>`_,
    `Non linear Gaussian <http://openturns.github.io/openturns/latest/theory/data_analysis/gaussian_calibration.html#non-linear-gaussian-calibration-3dvar>`_

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWizard_FirstPage.png
    :align: center

In the table of the next window:
  - *First column*: Select the inputs which will be calibrated by checking off the corresponding line
    (default: all inputs are calibrated)
    At least one input must be calibrated.
  - *Second column*: description of the variables (defined in the model)
  - *Third column*: Define the reference point of the calibration
    (default: value in the physical model definition)


.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWizard_SecondPage.png
    :align: center


The values of the table are expected to be floating points or integer.

When a rule is not respected:
  - an error message appears when clicking on the **Continue** button
  - it is impossible to go to the next page

7-1-1 Gaussian methods
~~~~~~~~~~~~~~~~~~~~~~

In the next window set up the prior distribution covariance matrix.
The window lists automatically the calibrated input variables in the table.
The mean values are defined in the table of the previous window.

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWizard_gaussianPrior.png
    :align: center

In the next window define the covariance matrix of the output observations error.
The window lists automatically the observed output variables in the table.
The mean is zero. Default standard deviation is 0.1.

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWizard_gaussianError.png
    :align: center

7-1-2 Linear methods
~~~~~~~~~~~~~~~~~~~~

In the last window set up the confidence interval length of the posterior distribution.

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWizard_lastPage_linear.png
    :align: center

7-1-3 Non linear methods
~~~~~~~~~~~~~~~~~~~~~~~~

In the last window set up:
  - the confidence interval length of the posterior distribution
  - estimation by Bootstrap resampling (default: unchecked)
      - the sample size (default: 100, positive integer expected)
  - the optimization stopping criteria:
      - the maximum number of function evaluations (default: 100, positive integer expected)
      - the errors: absolute, relative, residual and constraint errors (default: 1e-5, positive float expected)

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWizard_lastPage_nonlinear.png
    :align: center


7-2 Launch
''''''''''

When the **Calibration** window is validated, a new element appears in the study tree, below
the observations item.

Its context menu has the following actions:
  - **Rename**: Rename the analysis
  - **Modify**: Reopen the setting window to change the analysis parameters
  - **Export calibrated model**: Add a new physical model configured with the calibration result
  - **Remove**: Remove the analysis

This item is associated with a window showing the parameter list, a
progress bar and Run/Stop buttons, to launch or stop the analysis.

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibrationWindow.png
    :align: center

Click on the **Start** button to launch the analysis.


.. _calibrationresult:

7-3 Results
'''''''''''

When the analysis is finished, a result window appears.

.. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow.png
    :align: center

The list of outputs (left column) is only displayed in the **Prediction** tab:
it is used to select the output whose predictions are displayed.

The result window shows numerous tabs, some of which are interactively linked (Table, vs Observations, vs Inputs tabs):
when the user selects points on one of these representations, the same points are automatically selected in the other tabs.

The results window gathers the following tabs:

- The **Theta** tab includes:

    - The **Optimal** tab which displays two tables:

        - The **Optimal θ** table, which has one row per calibrated input variable:

            - *Input*: name of the calibrated input variable
            - *Value*: estimated value of the parameter (see below)
            - *Confidence interval at XX%*: interval of uncertainty of the estimated parameter,
              where XX is the confidence level defined in the analysis wizard (95% by default)

          The meaning of the last two columns depends on the calibration method:

            - For the **Gaussian (Bayesian) methods** (**Linear Gaussian** and **Non linear Gaussian**),
              *Value* is the maximum a posteriori (MAP) estimate, i.e. the most probable value of the parameter
              given the prior distribution and the observations. For the linear Gaussian method, the posterior
              distribution is Gaussian: the MAP is then its mean.
              The interval reflects the uncertainty on this estimate. It is computed on the posterior
              distribution of the parameters (credibility interval) or, when the bootstrap resampling option
              is enabled (optional for the non linear method), on the bootstrap distribution of the MAP
              (confidence interval). It accounts for the prior uncertainty as well as for the observation error.
            - For the **least squares methods** (**Linear least squares** and **Non linear least squares**),
              *Value* is the least squares estimate, i.e. the parameter value which minimizes the sum of the
              squared residuals (see `least squares calibration
              <http://openturns.github.io/openturns/latest/theory/data_analysis/code_calibration.html>`_).
              The interval is a confidence interval deduced from the distribution of the estimator: Gaussian
              approximation of the linearized model or, when the bootstrap resampling option is enabled
              (optional for the non linear method), bootstrap distribution. No prior information is involved.

          When the confidence interval cannot be computed, the column is equal to *Not available*.

        - The **Residual results** table, which has one row per observed output variable:

            - *Output*: name of the observed output variable
            - *σ(ε)*: standard deviation of the observation error (see below)
            - *σ(residuals) initial*: standard deviation of the residuals obtained with the initial values
              of the calibrated parameters
            - *σ(residuals) calibrated*: standard deviation of the residuals obtained with the calibrated values
            - *Normality test on calibrated residuals*: result of the `Cramér–von Mises normality test
              <https://openturns.github.io/openturns/latest/theory/data_analysis/cramer_vonmises_test.html>`_
              applied to the calibrated residuals: *True* if the Gaussian hypothesis is not rejected
              (p-value greater than 0.05), *False* otherwise. The name of the test is reminded by the tooltip
              of the column header.
            - *Normality test p-value*: p-value of the previous test, the Gaussian hypothesis being rejected
              when the p-value is lower than the 5% significance level
            - *RMSE initial*: root mean square error of the residuals obtained with the initial values
            - *RMSE calibrated*: root mean square error of the residuals obtained with the calibrated values

          The residuals are the differences between the observed outputs and the predictions of the model,
          for a given value of the calibrated parameters:

          .. math::

              \varepsilon_i(\theta) = y_i - f(x_i; \theta), \quad i = 1, \dots, n

          where :math:`y_i` are the observed outputs, :math:`x_i` the observed inputs, :math:`\theta` the
          calibrated parameters and :math:`n` the number of observations.
          The standard deviations are the sample standard deviations of these residuals and the RMSE is
          defined by:

          .. math::

              \mathrm{RMSE}(\theta) = \sqrt{\frac{1}{n} \sum_{i=1}^n \varepsilon_i(\theta)^2}

          The *initial* values are the values of the parameters before calibration: the prior mean for the
          Gaussian methods and the reference point defined in the wizard for the least squares methods.
          The *calibrated* values are the estimates reported in the **Optimal θ** table: posterior mean for
          the Gaussian methods (equal to the MAP when the posterior distribution is Gaussian) and least
          squares estimate for the least squares methods.

          The meaning of the *σ(ε)* column also depends on the method:

            - For the **Gaussian (Bayesian) methods**, the observation error is a modelling hypothesis:
              σ(ε) is the standard deviation entered by the user in the analysis wizard through the error
              covariance matrix of the observations. Comparing it with *σ(residuals) calibrated* indicates
              whether this hypothesis is consistent with the actual discrepancy between the model and the data.
            - For the **least squares methods**, the observation error is estimated from the data.
              With a linear model, :math:`\hat{\sigma}^2 = SSE / (N - p)` where SSE is the sum of the squared
              residuals over all observations and outputs, :math:`N` is the number of scalar observations
              (number of observations multiplied by the number of observed outputs) and :math:`p` is the
              number of calibrated parameters; a single error variance is then assumed for all the outputs and
              the same value is reported on each row. With a non linear model, a Gaussian distribution is
              fitted on the calibrated residuals, so that σ(ε) is close to *σ(residuals) calibrated*.

          The normality test is useful for both families of methods:

            - For the **Gaussian (Bayesian) methods**, it checks the Gaussian hypothesis made on the
              observation error.
            - For the **least squares methods**, the residuals are expected to be Gaussian and independent,
              so that the least squares estimate can be interpreted as the maximum likelihood estimate and so
              that the confidence intervals are relevant.

          The residuals can also be analyzed graphically in the **Residuals** and **Residuals QQ-plot** tabs.

          Finally, for studies created with anterior versions of the application, the predictions at the
          initial and calibrated parameter values are not stored in the results: the columns from
          *σ(residuals) initial* to *RMSE calibrated* are then equal to *Not available*.

    - The prior and posterior PDF of the calibrated inputs (**PDF** tab).
      For the least squares methods, the prior distributions are Dirac distributions: the initial values are
      displayed as vertical lines and the calibrated values as distributions.

      .. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow_param_dist.png
          :align: center

- The **Prediction** tab includes, for a selected output (left column):
    - The **Table** tab contains the observations, the observed inputs and the initial (prior) and calibrated
      (posterior) predictions and residuals values.
      The table can be exported (**Export** button).

      - Table interactivity:
          - Left-click (optional: + Ctrl) on lines to select them
          - Left-click on column header to sort values in ascending or descending order
          - Left-click on a column header and drag it in another place to change columns order

      .. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow_table.png
          :align: center

    - The **vs Observations** tab displays the initial (prior) and calibrated (posterior) predictions vs the output observations.
      The calibration performed well when the calibrated predictions (green points) are close to the observations
      (blue points), i.e. to the diagonal of the graph.

      - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
        select the data to plot
      - Graph interactivity:
          - Right-click to select points
          - Left-click to translate the graph
          - Mouse wheel up/down to zoom in/zoom out

      .. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow_vsObs.png
          :align: center

    - The **vs Inputs** tab displays the initial (prior) and calibrated (posterior) predictions vs the input observations.
      The calibration performed well when the calibrated predictions (green points) are close to the observations
      (blue points).

      - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
        select the data to plot and the variables to plot on X-axis (default: all predictions versus first observed input)
      - Graph interactivity:
          - Right-click to select points
          - Left-click to translate the graph
          - Mouse wheel up/down to zoom in/zoom out

      .. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow_vsIn.png
          :align: center

    - The **Residuals** tab displays:

        - the normal distribution of the observation error (blue curve), which is the hypothesis made on the
          error for the Gaussian methods and its estimation for the least squares methods
        - the kernel smoothing of the initial (prior) residuals (orange curve)
        - the kernel smoothing of the calibrated (posterior) residuals (green curve)

      The calibration performed well when the distribution of the calibrated residuals is centered on zero,
      symmetric, and close to the distribution of the observation error.
      The standard deviations of the initial and calibrated residuals are displayed below the graph
      (for the Gaussian methods, when the predictions are available); otherwise the estimated standard
      deviation of the observation error is displayed.

      - Use the :ref:`Graph settings <secondgraphsettings>` window to set up graphical parameters and
        select the data to plot
      - Graph interactivity:
          - Left-click to translate the graph
          - Mouse wheel up/down to zoom in/zoom out

      .. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow_residuals.png
          :align: center

    - The **Residuals QQ-plot** tab displays the residuals after calibration versus the Gaussian hypothesis
      - Blue points are the data and the red-dashed line is the Henry line

      - see `example <http://openturns.github.io/openturns/master/auto_calibration/least_squares_and_gaussian_calibration/plot_calibration_chaboche.html#id1>`__ from OpenTURNS documentation

      .. image:: /user_manual/graphical_interface/deterministic_analysis/calibration_ResultWindow_residualsQQ.png

- The **Parameters** tab reminds the user of all the parameters values to perform the analysis.



.. _calibratedmodelexport:

7-4 Export the calibrated model
'''''''''''''''''''''''''''''''

Once a calibration has produced a valid result, a new physical model can be added to the study:
  - with the **Export calibrated model** action in the context menu of the calibration analysis
  - with the **Export calibrated model** box of the physical model diagram

The diagram box opens a window listing the valid calibrations of the model, from which the
calibration to export can be selected.

The source physical model is left unchanged. In the new model:
  - each calibrated input is a stochastic input. Its default value is the calibrated value
    (the maximum a posteriori of the parameters) and its distribution is the corresponding
    marginal of the distribution of the calibrated parameters, described below;
  - the dependence between the calibrated inputs is transferred when the parameters are not
    independent, through the copula of the distribution of the calibrated parameters;
  - inputs explicitly fixed during the calibration are fixed at their configured values;
  - the other inputs are unchanged.

The distribution of the calibrated parameters depends on the method:

  - **linear methods** (least squares and Gaussian) and **non linear methods without Bootstrap
    resampling**: the calibration result is a multivariate normal distribution centered on the
    calibrated value, obtained by linearizing the model around it. Its covariance matrix is:

      - for the least squares methods :math:`\hat{\sigma}^2 (J^T J)^{-1}`, where :math:`J` is
        the Jacobian of the residuals with respect to the parameters at the calibrated value and
        :math:`\hat{\sigma}^2` the variance of the residuals estimated from the observations
        (sum of the squared residuals divided by the number of residuals minus the number of
        calibrated parameters);
      - for the Gaussian methods the covariance of the Gaussian posterior, obtained by combining
        the prior distribution and the observations error covariance entered in the wizard, the
        model being linearized around the calibrated value.

    These distributions are meaningful when the model is close to linear in the range of the
    parameter uncertainty.

  - **non linear methods with Bootstrap resampling**: the calibration is performed again on
    samples drawn with replacement from the observations. The calibration result then describes
    the distribution of the calibrated value under resampling, estimated from the resampled
    values by kernel smoothing. This is neither a posterior distribution nor a normal
    distribution, so it cannot be used as is in a physical model: the calibrated inputs use the
    normal distribution having the same mean vector and the same covariance matrix as this
    distribution. Therefore:

      - the shape of the distribution is approximated by a Gaussian one: skewed or multimodal
        distributions of the resampled values are not reproduced;
      - the covariance matrix includes the variance contributed by the kernel smoothing;
      - the default value of the calibrated inputs is the calibrated value, which differs
        slightly from the mean of the distribution.

    When the covariance matrix of this distribution is not positive definite (for instance when
    a parameter is blocked at a bound of the calibration), the normal distribution cannot be
    built and the calibrated inputs are exported as deterministic inputs fixed at the
    calibrated values.

.. note::
  The distribution of the calibrated parameters is not truncated by the bounds of the
  calibration, so a normal distribution may give values outside of them (for example negative
  values for a parameter which must be positive). Check that the exported standard deviations
  are small enough for your application.

The exported model can then be used for any other analysis, such as a design of experiments,
a sensitivity analysis or a reliability analysis.
- The **Model** tab shows the model content used to perform the analysis.
