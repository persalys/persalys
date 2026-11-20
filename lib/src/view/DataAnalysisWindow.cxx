//                                               -*- C++ -*-
/**
 *  @brief QMdiSubWindow for the analysis of data
 *
 *  Copyright 2015-2026 EDF-Phimeca
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public License
 *  along with this library.  If not, see <http://www.gnu.org/licenses/>.
 *
 */
#include "persalys/DataAnalysisWindow.hxx"

#include "persalys/QtTools.hxx"
#include "persalys/DesignOfExperimentWindow.hxx"
#include "persalys/MinMaxTableGroupBox.hxx"
#include "persalys/MomentsEstimatesTableGroupBox.hxx"
#include "persalys/ParametersTableView.hxx"
#include "persalys/ExportableTableView.hxx"
#include "persalys/SampleTableModel.hxx"
#include "persalys/GraphConfigurationWidget.hxx"
#include "persalys/ErrorWidget.hxx"
#include "persalys/BoxPlot.hxx"
#include "persalys/PlotMatrixConfigurationWidget.hxx"

#ifdef PERSALYS_HAVE_PARAVIEW
#include "persalys/PVServerManagerInterface.hxx"
#include "persalys/PVServerManagerSingleton.hxx"
#include "persalys/PVParCooViewWidget.hxx"
#include "persalys/PVMatrixPlotViewWidget.hxx"
#include "persalys/PVPlotSettingWidget.hxx"
#include "persalys/PVXYChartViewWidget.hxx"
#include "persalys/PVXYChartSettingWidget.hxx"

#include <pqLinksModel.h>
#include <pqApplicationCore.h>
#endif

#include <openturns/Normal.hxx>
#include <openturns/DistFunc.hxx>

#include <QVBoxLayout>
#include <QHeaderView>
#include <QSplitter>
#include <QSortFilterProxyModel>
#include <QPushButton>

using namespace OT;

namespace PERSALYS
{

DataAnalysisWindow::DataAnalysisWindow(Item * item, QWidget * parent)
  : ResultWindow(item, parent)
  , designOfExperiment_()
  , result_()
  , hasMaximumCV_(false)
  , hasMaximumCILength_(false)
  , sampleSizeTitle_(tr("Total sample size"))
  , analysisStopCriteriaMessage_()
  , analysisErrorMessage_()
  , failedInputSample_()
  , notEvaluatedInputSample_()
  , resultsSampleIsValid_(true)
  , inputNames_(QStringList())
  , inAxisTitles_(QStringList())
  , outputNames_(QStringList())
  , outAxisTitles_(QStringList())
  , isConfidenceIntervalRequired_(false)
  , levelConfidenceInterval_(0.)
  , showTable_(false)
  , titleLabel_(new TitleLabel)
{
}


void DataAnalysisWindow::initializeVariablesNames()
{
  PhysicalModel model;
  if (designOfExperiment_.hasPhysicalModel())
    model = designOfExperiment_.getPhysicalModel();
  else
    LOGWARN("DataAnalysisWindow::initializeVariablesNames() - No physical model associated to the design of experiment " + designOfExperiment_.getName());

  // inputs
  if (designOfExperiment_.getInputSample().getSize())
  {
    inputNames_ = QtOT::DescriptionToStringList(designOfExperiment_.getInputSample().getDescription());
    inAxisTitles_ = QtOT::GetVariableAxisLabels(model, designOfExperiment_.getInputSample().getDescription());
  }
  // outputs
  if (designOfExperiment_.getOutputSample().getSize())
  {
    outputNames_ = QtOT::DescriptionToStringList(designOfExperiment_.getOutputSample().getDescription());
    outAxisTitles_ = QtOT::GetVariableAxisLabels(model, designOfExperiment_.getOutputSample().getDescription());
  }
}


void DataAnalysisWindow::buildInterface()
{
  // get output info
  initializeVariablesNames();
  QStringList variablesNames = outputNames_ + inputNames_;

  QVBoxLayout * widgetLayout = new QVBoxLayout(this);

  widgetLayout->addWidget(titleLabel_);

  // main splitter
  QSplitter * mainWidget = new QSplitter(Qt::Horizontal);

  // - list outputs
  variablesGroupBox_ = new QGroupBox(tr("Variables"));
  QVBoxLayout * groupBoxLayout = new QVBoxLayout(variablesGroupBox_);

  variablesListWidget_ = new VariablesListWidget;
  fillListWidget();
  groupBoxLayout->addWidget(variablesListWidget_);

  mainWidget->addWidget(variablesGroupBox_);
  mainWidget->setStretchFactor(0, 1);

  tabWidget_ = new QTabWidget;
  fillTabWidget();

  mainWidget->addWidget(tabWidget_);
  mainWidget->setStretchFactor(1, 10);

  widgetLayout->addWidget(mainWidget, 1);
}


void DataAnalysisWindow::buildLazyTab(int index)
{
  if (lazyTabsBuilt_.contains(index))
    return;

  // --- deferred PV tab block: create all PV tabs on first access ---
  if (pvPlaceholderStart_ >= 0 && index >= pvPlaceholderStart_)
  {
    tabWidget_->blockSignals(true);

    // save any non-PV tabs that come after the PV block (Parameters, Model)
    const int afterStart = pvPlaceholderStart_ + pvPlaceholderCount_;
    const int totalBefore = tabWidget_->count();
    QList<QWidget*> afterWidgets;
    QStringList afterTexts;
    QSet<int> afterTabBuilt;
    for (int i = afterStart; i < totalBefore; ++i)
    {
      afterWidgets.append(tabWidget_->widget(i));
      afterTexts.append(tabWidget_->tabText(i));
      if (lazyTabsBuilt_.contains(i))
        afterTabBuilt.insert(i - afterStart);
    }

    // remove after-tabs and PV placeholders (reverse order)
    for (int i = totalBefore - 1; i >= afterStart; --i)
      tabWidget_->removeTab(i);
    for (int i = afterStart - 1; i >= pvPlaceholderStart_; --i)
      tabWidget_->removeTab(i);

    // create all PV tabs (they are appended at the end)
#ifdef PERSALYS_HAVE_PARAVIEW
    addParaviewWidgetsTabs();
#endif

    // mark the newly created PV tabs as built
    for (int i = pvPlaceholderStart_; i < tabWidget_->count(); ++i)
      lazyTabsBuilt_.insert(i);

    // re-add the non-PV tabs that were saved
    for (int i = 0; i < afterWidgets.size(); ++i)
    {
      tabWidget_->addTab(afterWidgets[i], afterTexts[i]);
      const int newIndex = tabWidget_->count() - 1;
      if (afterTabBuilt.contains(i))
        lazyTabsBuilt_.insert(newIndex);
    }

    // PV block is no longer tracked separately
    pvPlaceholderStart_ = -1;
    pvPlaceholderCount_ = 0;

    tabWidget_->setCurrentIndex(index);
    tabWidget_->blockSignals(false);
    return;
  }

  const QString tabText = tabWidget_->tabText(index);
  tabWidget_->blockSignals(true);
  lazyTabsBuilt_.insert(index);
  tabWidget_->removeTab(index);

  const int oldCount = tabWidget_->count();

  if (tabText == tr("Distribution"))
    addPDF_CDFTab();
  else if (tabText == tr("Box plots"))
    addBoxPlotTab();
  else if (tabText == tr("Dependence"))
    addDependenceTab();
  else if (tabText == tr("Table"))
    addTableTab();
  else if (tabText == tr("Plot matrix"))
    addPlotMatrixTab();
  else if (tabText == tr("Scatter plot"))
    addScatterPlotsTab();
  else if (tabText == tr("Parameters") && parametersWidget_)
    tabWidget_->addTab(parametersWidget_, tr("Parameters"));
  else if (tabText == tr("Model") && modelDescriptionWidget_)
    tabWidget_->addTab(modelDescriptionWidget_, tr("Model"));
  else
  {
    tabWidget_->blockSignals(false);
    return;
  }

  // if no tab was added (e.g. conditional add*Tab that decided to skip)
  if (tabWidget_->count() == oldCount)
  {
    tabWidget_->insertTab(index, new QWidget, tabText);
    tabWidget_->blockSignals(false);
    return;
  }

  // move the newly added tab to the right position
  QWidget *newWidget = tabWidget_->widget(tabWidget_->count() - 1);
  const QString newText = tabWidget_->tabText(tabWidget_->count() - 1);
  tabWidget_->removeTab(tabWidget_->count() - 1);
  tabWidget_->insertTab(index, newWidget, newText);
  tabWidget_->setCurrentIndex(index);
  tabWidget_->blockSignals(false);
}


void DataAnalysisWindow::fillListWidget()
{
  variablesListWidget_->addItems(outputNames_ + inputNames_);
  for (int i = 0; i < outputNames_.size(); ++i)
    variablesListWidget_->item(i)->setData(Qt::UserRole, inputNames_.size() + i);
  for (int i = 0; i < inputNames_.size(); ++i)
    variablesListWidget_->item(outputNames_.size() + i)->setData(Qt::UserRole, i);

  variablesListWidget_->setCurrentRow(0);
}


void DataAnalysisWindow::fillTabWidget()
{
  // tab: Summary (eager, shown first)
  addSummaryTab();
  // the summary tab is built eagerly: mark it as already built so that
  // buildLazyTab() does not remove it when the tab is re-selected
  lazyTabsBuilt_.insert(0);
  if (designOfExperiment_.getSample().getSize() > 1)
  {
    // lazy tabs: only add placeholders for tabs that can actually be built
    if (hasPDF_CDFData())
      tabWidget_->addTab(new QWidget, tr("Distribution"));
    if (hasBoxPlotData())
      tabWidget_->addTab(new QWidget, tr("Box plots"));
    if (doMultivariate_)
      tabWidget_->addTab(new QWidget, tr("Dependence"));
  }
#ifdef PERSALYS_HAVE_PARAVIEW
  if (SubWindow::SupportsOpenGL_3_2())
  {
    canUseParaview_ = true;
  }
#endif
  if (canUseParaview_ && doMultivariate_)
  {
    // PV tabs are built lazily on first click via buildLazyTab
    pvPlaceholderStart_ = tabWidget_->count();
    tabWidget_->addTab(new QWidget, tr("Table"));
    ++pvPlaceholderCount_;
    if (designOfExperiment_.getSample().getDimension() > 1 && designOfExperiment_.getSample().getSize() > 1)
    {
      tabWidget_->addTab(new QWidget, tr("Parallel coordinates plot"));
      ++pvPlaceholderCount_;
      tabWidget_->addTab(new QWidget, tr("Plot matrix"));
      ++pvPlaceholderCount_;
      tabWidget_->addTab(new QWidget, tr("Scatter plot"));
      ++pvPlaceholderCount_;
    }
  }
  else if (doMultivariate_)
  {
    tabWidget_->addTab(new QWidget, tr("Table"));
    if (designOfExperiment_.getSample().getDimension() > 1 && designOfExperiment_.getSample().getSize() > 1)
    {
      tabWidget_->addTab(new QWidget, tr("Plot matrix"));
      tabWidget_->addTab(new QWidget, tr("Scatter plot"));
    }
  }

  if (parametersWidget_)
    tabWidget_->addTab(new QWidget, tr("Parameters"));
  if (modelDescriptionWidget_)
    tabWidget_->addTab(new QWidget, tr("Model"));

  connect(tabWidget_, &QTabWidget::currentChanged, this, &DataAnalysisWindow::updateVariablesListVisibility);
  connect(tabWidget_, &QTabWidget::currentChanged, this, &DataAnalysisWindow::buildLazyTab);
}


void DataAnalysisWindow::addSummaryTab()
{
  QScrollArea * scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);

  QWidget * tab = new QWidget;
  QGridLayout * tabLayout = new QGridLayout(tab);

  // -- results --
  int row = 0;

  // Stopping criteria
  const QString groupBoxTitle = (analysisStopCriteriaMessage_.isEmpty()) ? tr("") : tr("Stopping criteria");
  QGroupBox * parametersGroupBox = new QGroupBox(groupBoxTitle);
  QVBoxLayout * parametersGroupBoxLayout = new QVBoxLayout(parametersGroupBox);

  // - if algo with a Stopping criteria
  if (!analysisStopCriteriaMessage_.isEmpty())
  {
    QLabel * stopCriteriaLabel = new QLabel(analysisStopCriteriaMessage_);
    parametersGroupBoxLayout->addWidget(stopCriteriaLabel);
  }
  // - if algo with an error message
  if (!analysisErrorMessage_.isEmpty())
  {
    ErrorWidget * analysisErrorMessageLabel = new ErrorWidget;
    analysisErrorMessageLabel->setFramelessErrorMessage(analysisErrorMessage_);
    parametersGroupBoxLayout->addWidget(analysisErrorMessageLabel);
  }

  // parameters values
  QStringList namesList;
  QStringList valuesList;

  // - sample size
  namesList << sampleSizeTitle_;

  const UnsignedInteger totalSampleSize = designOfExperiment_.getSample().getSize() + failedInputSample_.getSize() + notEvaluatedInputSample_.getSize();

  valuesList << QString::number(totalSampleSize);

  // - number of inputs
  addInputsDimensionRow(namesList, valuesList);

  Indices changeColorIndex;
  // - elapsed time
  if (result_.getElapsedTime() > 0.)
  {
      namesList << tr("Evaluated samples") << tr("Failed samples");
      const OT::UnsignedInteger evaluatedSamples = totalSampleSize - notEvaluatedInputSample_.getSize();
      const OT::UnsignedInteger failedSamples = failedInputSample_.getSize();
      if (notEvaluatedInputSample_.getSize())
        changeColorIndex.add(namesList.size() - 2);
      if (failedInputSample_.getSize())
        changeColorIndex.add(namesList.size() - 1);
      const double evaluatedPercent = totalSampleSize > 0 ? 100.0 * static_cast<double>(evaluatedSamples) / static_cast<double>(totalSampleSize) : 100.0;
      const double failedPercent = evaluatedSamples > 0 ? 100.0 * static_cast<double>(failedSamples) / static_cast<double>(evaluatedSamples) : 100.0;

      valuesList << QString("%1 (%2%)").arg(evaluatedSamples).arg(QString::number(evaluatedPercent, 'f', 2));
      valuesList << QString("%1 (%2%)").arg(failedSamples).arg(QString::number(failedPercent, 'f', 2));


    namesList << tr("Elapsed time");
    valuesList << QtOT::FormatDuration(result_.getElapsedTime());
  }
  // - coef of variation
  if (hasMaximumCV_)
  {
    namesList << tr("Sample mean CV");
    const UnsignedInteger nbInputs =  designOfExperiment_.getInputSample().getDimension();
    const Scalar sqrtSampleSize = sqrt(static_cast<Scalar>(designOfExperiment_.getInputSample().getSize()));
    Scalar maxCoefOfVariation = 0.;
    for (UnsignedInteger i = nbInputs; i < result_.getCoefficientOfVariation().getSize(); ++i)
      if (result_.getCoefficientOfVariation()[i].getSize() == 1)
        maxCoefOfVariation = std::max(result_.getCoefficientOfVariation()[i][0] / sqrtSampleSize, maxCoefOfVariation);
    valuesList << QString::number(maxCoefOfVariation);
  }

  // - CI length
  if (hasMaximumCILength_)
  {
    namesList << tr("Sample maximum CI length");
    const UnsignedInteger nbInputs =  designOfExperiment_.getInputSample().getDimension();
    const Scalar sqrtSampleSize = sqrt(designOfExperiment_.getInputSample().getSize());
    Scalar maxCILength = 0.;
    for (UnsignedInteger i = nbInputs; i < result_.getCoefficientOfVariation().getSize(); ++i)
      if (result_.getStandardDeviation()[i].getSize() == 1)
      {
        Scalar CI = 2 * result_.getStandardDeviation()[i][0] * DistFunc::qNormal(0.5 * (1 + levelConfidenceInterval_)) / sqrtSampleSize;
        maxCILength = std::max(CI, maxCILength);
      }
    valuesList << QString::number(maxCILength);
  }

  auto * table = new ParametersTableView(namesList, valuesList, true, true);
  for (UnsignedInteger i = 0 ; i < changeColorIndex.getSize() ; ++i)
  {
    const int index = static_cast<int>(changeColorIndex[i]);
    table->setValueAt(index, valuesList[index], QColor("orange"));
  }
  parametersGroupBoxLayout->addWidget(table);
  tabLayout->addWidget(parametersGroupBox, row, 0);

  // moments estimation
  addMomentsEstimatesToLayout(tabLayout, row);

  // min/max table
  addMinMaxTableToLayout(tabLayout, row, designOfExperiment_);

  tabLayout->setRowStretch(++row, 1);
  scrollArea->setWidget(tab);
  tabWidget_->addTab(scrollArea, tr("Summary"));
}


bool DataAnalysisWindow::addMomentsEstimatesToLayout(QGridLayout * layout, int & row) const
{
  if (!result_.getMean().getSize())
    return false;

  // we want to display output results before the input results
  // input indices
  Indices inInd(inputNames_.size());
  inInd.fill();
  // output indices
  Indices ind(outputNames_.size());
  ind.fill(inputNames_.size());
  // indices with good order
  ind.add(inInd);

  MomentsEstimatesTableGroupBox * estimatesGroupBox = new MomentsEstimatesTableGroupBox(result_,
      isConfidenceIntervalRequired_,
      levelConfidenceInterval_,
      ind);

  layout->addWidget(estimatesGroupBox, ++row, 0);
  connect(variablesListWidget_, &VariablesListWidget::currentRowChanged, estimatesGroupBox, &MomentsEstimatesTableGroupBox::setCurrentIndexStackedWidget);

  return true;
}


void DataAnalysisWindow::addMinMaxTableToLayout(QGridLayout * layout, int & row, const DesignOfExperiment & doe) const
{
  MinMaxTableGroupBox * minMaxTableGroupBox = new MinMaxTableGroupBox(doe, false);
  layout->addWidget(minMaxTableGroupBox, ++row, 0);
  connect(variablesListWidget_, &VariablesListWidget::currentRowChanged, minMaxTableGroupBox, &MinMaxTableGroupBox::setCurrentIndexStackedWidget);
}


DesignOfExperiment DataAnalysisWindow::getMultivariateDesignOfExperiment() const
{
  return designOfExperiment_;
}


bool DataAnalysisWindow::hasPDF_CDFData() const
{
  return result_.getPDF().getSize() && result_.getCDF().getSize();
}


bool DataAnalysisWindow::hasBoxPlotData() const
{
  return result_.getMedian().getSize() && result_.getFirstQuartile().getSize() &&
      result_.getThirdQuartile().getSize() && result_.getOutliers().getSize();
}


void DataAnalysisWindow::addPDF_CDFTab()
{
  if (!hasPDF_CDFData())
    return;

  QScrollArea * scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);
  ResizableStackedWidget * tabStackedWidget = new ResizableStackedWidget;
  connect(variablesListWidget_, &VariablesListWidget::currentRowChanged, tabStackedWidget, &ResizableStackedWidget::setCurrentIndex);

  const QStringList variablesNames = outputNames_ + inputNames_;
  const QStringList variablesAxisTitles = outAxisTitles_ + inAxisTitles_;

  // we want to display output results before the input results
  // input indices
  Indices inInd(inputNames_.size());
  inInd.fill();
  // output indices
  Indices ind(outputNames_.size());
  ind.fill(inputNames_.size());
  // indices with good order
  ind.add(inInd);

  for (int i = 0; i < variablesNames.size(); ++i)
  {
    ResizableStackedWidget * stackedWidget = new ResizableStackedWidget;
    Sample marginalNoNan = designOfExperiment_.getMarginalWithoutNaN(ind[i]);

    // PDF
    PlotWidget * pdfPlot = new PlotWidget(tr("distributionPDF"));
    pdfPlot->plotHistogram(marginalNoNan);
    if (result_.getPDF()[ind[i]].getSize())
      pdfPlot->plotCurve(result_.getPDF()[ind[i]]);
    pdfPlot->setTitle(tr("PDF:") + " " + variablesNames[i]);
    pdfPlot->setAxisTitle(QwtPlot::xBottom, variablesAxisTitles[i]);
    pdfPlot->setAxisTitle(QwtPlot::yLeft, tr("Density"));

    stackedWidget->addWidget(pdfPlot);

    // CDF
    PlotWidget * cdfPlot = new PlotWidget(tr("distributionCDF"));
    cdfPlot->plotHistogram(marginalNoNan, PlotWidget::CDF);
    if (result_.getCDF()[ind[i]].getSize())
      cdfPlot->plotCurve(result_.getCDF()[ind[i]]);
    cdfPlot->setTitle(tr("CDF:") + " " + variablesNames[i]);
    cdfPlot->setAxisTitle(QwtPlot::xBottom, variablesAxisTitles[i]);
    cdfPlot->setAxisTitle(QwtPlot::yLeft, tr("CDF"));

    stackedWidget->addWidget(cdfPlot);

    // Survival Function, backwards compatibility
    PlotWidget * survPlot = new PlotWidget(tr("distributionSurvivalFunction"));
    if (result_.getSurvivalFunction().getSize())
    {
      survPlot->plotHistogram(marginalNoNan, PlotWidget::Survival);
      if (result_.getSurvivalFunction()[ind[i]].getSize())
        survPlot->plotCurve(result_.getSurvivalFunction()[ind[i]]);
      survPlot->setTitle(tr("SurvivalFunction:") + " " + variablesNames[i]);
      survPlot->setAxisTitle(QwtPlot::xBottom, variablesAxisTitles[i]);
      survPlot->setAxisTitle(QwtPlot::yLeft, tr("SurvivalFunction"));
      stackedWidget->addWidget(survPlot);
    }

    // Graph Setting
    QVector<PlotWidget*> listPlotWidgets;
    listPlotWidgets.append(pdfPlot);
    listPlotWidgets.append(cdfPlot);
    if (result_.getSurvivalFunction().getSize())
      listPlotWidgets.append(survPlot);
    PDFGraphSetting * graphSetting = new PDFGraphSetting(listPlotWidgets, PDFGraphSetting::Distribution, this);
    connect(graphSetting, &PDFGraphSetting::currentPlotChanged, stackedWidget, &ResizableStackedWidget::setCurrentIndex);

    tabStackedWidget->addWidget(new WidgetBoundToDockWidget(stackedWidget, graphSetting, this));
  }

  scrollArea->setWidget(tabStackedWidget);
  tabWidget_->addTab(scrollArea, tr("Distribution"));
}


void DataAnalysisWindow::addBoxPlotTab()
{
  if (!hasBoxPlotData())
    return;

  QScrollArea * scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);
  QWidget * mainWidget = new QWidget;
  QVBoxLayout * mainLayout = new QVBoxLayout(mainWidget);

  const QStringList variablesNames = outputNames_ + inputNames_;
  const QStringList variablesAxisTitles = outAxisTitles_ + inAxisTitles_;

  // we want to display output results before the input results
  // input indices
  Indices inInd(inputNames_.size());
  inInd.fill();
  // output indices
  Indices ind(outputNames_.size());
  ind.fill(inputNames_.size());
  // indices with good order
  ind.add(inInd);

  BoxPlot * plot = new BoxPlot(variablesNames);
  QList<bool> checked;
  Point max = designOfExperiment_.getSample().getMax();
  Point min = designOfExperiment_.getSample().getMin();

  for (int i = 0; i < variablesNames.size(); ++i)
  {
    checked << !(max[ind[i]] == min[ind[i]]);
    plot->addBoxPlot(result_, ind[i]);
  }
  // Graph Setting
  BoxPlotGraphSetting * graphSetting = new BoxPlotGraphSetting(plot, variablesNames, checked, this);
  mainLayout->addWidget(new WidgetBoundToDockWidget(plot, graphSetting, this));

  scrollArea->setWidget(mainWidget);
  tabWidget_->addTab(scrollArea, tr("Box plots"));
}


void DataAnalysisWindow::addDependenceTab()
{
  if (!doMultivariate_)
    return;

  const Sample sample = getMultivariateDesignOfExperiment().getSample();
  const CorrelationMatrix C(sample.computeSpearmanCorrelation());
  const UnsignedInteger dim = sample.getDimension();

  // consider only significantly non-zero correlations
  const double alpha = 0.05;
  const double epsilon = Normal().computeQuantile(1 - alpha)[0] / std::sqrt(sample.getSize() - 1);

  QWidget * mainWidget = new QWidget;
  QVBoxLayout * mainLayout = new QVBoxLayout(mainWidget);

  QGroupBox * gpBox = new QGroupBox(tr("Spearman's matrix estimate"));
  QHBoxLayout * gpBoxLayout = new QHBoxLayout(gpBox);

  // table widget
  ExportableTableView * tableView = new ExportableTableView;
  tableView->setExportableAsImage(true);

  CustomStandardItemModel * tableModel = new CustomStandardItemModel(dim, dim, tableView);

  for (UnsignedInteger i = 0; i < dim; ++i)
  {
    for (UnsignedInteger j = 0; j < dim; ++j)
    {
      QStandardItem * item = new QStandardItem;
      item->setData(C(i, j), Qt::UserRole + 10);
      item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
      item->setFlags(item->flags() & ~Qt::ItemIsEditable);

      if (i != j)
      {
        item->setText(QString::number(C(i, j), 'g', 3));
        // set Background color
        if (std::abs(C(i, j)) > epsilon)
        {
          if (C(i, j) < -0.7)
            // #3082d0: L~21%, black text contrast 5.2:1 — passes WCAG AA
            item->setBackground(QBrush("#3082d0"));  //dark blue
          else if (C(i, j) >= -0.7 && C(i, j) < -0.3)
            item->setBackground(QBrush("#7ab3f2"));  //sky blue (L~71%)
          else if (C(i, j) >= -0.3 && C(i, j) < 0.)
            item->setBackground(QBrush("#d4e8fb"));  //light sky blue (L~91%)
          else if (C(i, j) > 0. && C(i, j) <= 0.3)
            item->setBackground(QBrush("#fadec3"));  //light peach (L~93%)
          else if (C(i, j) > 0.3 && C(i, j) <= 0.7)
            item->setBackground(QBrush("#f09a3e"));  //amber (L~59%)
          else if (C(i, j) > 0.7)
            item->setBackground(QBrush("#c96d0a"));  //dark amber (L~41%)
        }
      }
      else
      {
        item->setText("1.");
        item->setBackground(Qt::black);
        item->setForeground(Qt::white);  // white text needed: black-on-black = invisible
      }
      tableModel->setItem(i, j, item);
    }
  }
  QStringList headers(QtOT::DescriptionToStringList(sample.getDescription()));
  tableModel->setHorizontalHeaderLabels(headers);
  tableModel->setVerticalHeaderLabels(headers);
  tableModel->setIncludeHeadersInExport(true);

  tableView->setModel(tableModel);
  tableView->resizeColumnsToContents();
  gpBoxLayout->addWidget(tableView);

  // color bar
  QStringList labels;
  labels << "ρ > 0.7"
         << "0.3 < ρ ≤ 0.7"
         << "ε < ρ ≤ 0.3"
         << "-ε ≤ ρ ≤ ε"
         << "-0.3 ≤ ρ < -ε"
         << "-0.7 ≤ ρ < -0.3"
         << "ρ < -0.7";
  QStringList colors;
  colors << "#c96d0a" << "#f09a3e" << "#fadec3" << "#ffffff" << "#d4e8fb" << "#7ab3f2" << "#3082d0";

  QTableView * colorTable = new QTableView;
  colorTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  colorTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  colorTable->setFocusPolicy(Qt::NoFocus);
  colorTable->setSelectionMode(QAbstractItemView::NoSelection);
  colorTable->setShowGrid(false);
  colorTable->setAccessibleName(tr("Color legend for Spearman's coefficient"));

  QStandardItemModel * colorTableModel = new QStandardItemModel(labels.size(), 1, colorTable);
  for (int i = 0; i < labels.size(); ++i)
  {
    QPixmap px(20, 20);
    px.fill(colors[i]);
    colorTableModel->setItem(i, 0, new QStandardItem(px, labels[i]));
  }
  colorTableModel->setHorizontalHeaderLabels(QStringList() << tr("Spearman's coefficient"));
  colorTable->setModel(colorTableModel);

  colorTable->resizeColumnsToContents();
  colorTable->verticalHeader()->resizeSections(QHeaderView::ResizeToContents);
  const int w = colorTable->horizontalHeader()->length();
  const int h = colorTable->verticalHeader()->length() + colorTable->horizontalHeader()->height();
  const QMargins margins(colorTable->contentsMargins());
  colorTable->setFixedSize(w + margins.left() + margins.right(), h + margins.top() + margins.bottom());
  colorTable->verticalHeader()->hide();

  gpBoxLayout->addWidget(colorTable, 0, Qt::AlignTop);

  mainLayout->addWidget(gpBox);

  tabWidget_->addTab(mainWidget, tr("Dependence"));
}

void DataAnalysisWindow::addPlotMatrixTab()
{
  if (!doMultivariate_)
    return;

  if (!boundPlotMatrixWidget_)
  {
    const Sample sample{getMultivariateDesignOfExperiment().getSample()};
    PlotMatrixWidget * plotMatrixWidget = new PlotMatrixWidget(sample, sample);
    plotMatrixWidget->setInputNames(inputNames_);
    plotMatrixWidget->setOutputNames(outputNames_);

    PlotMatrixConfigurationWidget * plotMatrixSettingWidget = new PlotMatrixConfigurationWidget(plotMatrixWidget, this);
    boundPlotMatrixWidget_ = new WidgetBoundToDockWidget(plotMatrixWidget, plotMatrixSettingWidget, this);
  }

  const QString tabName = canUseParaview_ ? tr("Full Plot Matrix") : tr("Plot matrix");
  plotMatrixTabIndex_ = tabWidget_->addTab(boundPlotMatrixWidget_, tabName);
  lazyTabsBuilt_.insert(plotMatrixTabIndex_);
}

void DataAnalysisWindow::removePlotMatrixTab()
{
  if (plotMatrixTabIndex_ > 0)
  {
    tabWidget_->removeTab(plotMatrixTabIndex_);
    lazyTabsBuilt_.remove(plotMatrixTabIndex_);
  }
  
  plotMatrixTabIndex_ = -1;
}

void DataAnalysisWindow::addScatterPlotsTab()
{
  if (!doMultivariate_)
    return;

  const DesignOfExperiment doe = getMultivariateDesignOfExperiment();
  QVector<PlotWidget*> listScatterPlotWidgets = PlotWidget::GetListScatterPlots(doe.getInputSample(),
      doe.getOutputSample(),
      failedInputSample_,
      inputNames_,
      inAxisTitles_,
      outputNames_,
      outAxisTitles_);

  ResizableStackedWidget * stackedWidget = new ResizableStackedWidget;
  for (int i = 0; i < listScatterPlotWidgets.size(); ++i)
    stackedWidget->addWidget(listScatterPlotWidgets[i]);

  ScatterGraphSetting * scatterSettingWidget = new ScatterGraphSetting(listScatterPlotWidgets, inputNames_, outputNames_, this);
  connect(scatterSettingWidget, &ScatterGraphSetting::currentPlotChanged, stackedWidget, &ResizableStackedWidget::setCurrentIndex);

  tabWidget_->addTab(new WidgetBoundToDockWidget(stackedWidget, scatterSettingWidget, this), tr("Scatter plot"));
}


void DataAnalysisWindow::addTableTab()
{
  // if no failed points and no not evaluated points:
  if (!failedInputSample_.getSize() && !notEvaluatedInputSample_.getSize())
  {
    // Well evaluated points table
    tabWidget_->addTab(ExportableTableView::GetSampleTableViewWidget(getItem(), designOfExperiment_.getSample()), tr("Table"));
  }
  else
  {
    tablesTabWidget_ = new QTabWidget;

    // tab with well evaluated points
    tablesTabWidget_->addTab(ExportableTableView::GetSampleTableViewWidget(getItem(), designOfExperiment_.getSample()), tr("Points"));

    // tab with failed points
    if (failedInputSample_.getSize())
    {
      tablesTabWidget_->addTab(ExportableTableView::GetSampleTableViewWidget(getItem(), failedInputSample_), tr("Failed points"));
      if (errorDescription_.getSize())
        addErrorTable();
    }
    // tab with not evaluated points
    if (notEvaluatedInputSample_.getSize())
    {
      tablesTabWidget_->addTab(ExportableTableView::GetSampleTableViewWidget(getItem(), notEvaluatedInputSample_), tr("Non-evaluated points"));
    }

    tabWidget_->addTab(tablesTabWidget_, tr("Table"));
  }
}


#ifdef PERSALYS_HAVE_PARAVIEW
void DataAnalysisWindow::addParaviewWidgetsTabs()
{
  // get data info
  const UnsignedInteger failedInSampleSize = failedInputSample_.getSize();
  const UnsignedInteger notEvalInSampleSize = notEvaluatedInputSample_.getSize();
  const Sample sample = designOfExperiment_.getSample();
  const Sample inSample = designOfExperiment_.getInputSample();
  const UnsignedInteger inSampleSize = inSample.getSize();
  const UnsignedInteger inSampleDim = inSample.getDimension();

  // table tab
  // with paraview the table is always shown in order to use the selection behavior
  PVSpreadSheetViewWidget * pvSpreadSheetWidget = new PVSpreadSheetViewWidget(this, PVServerManagerSingleton::Get());

  // if no failed points and no not evaluated points:
  if (!failedInSampleSize && !notEvalInSampleSize)
  {
    tabWidget_->addTab(PVSpreadSheetViewWidget::GetSpreadSheetViewWidget(pvSpreadSheetWidget, sample, getItem()), tr("Table"));
  }
  else
  {
    // Table tab ------------------------------------------
    tablesTabWidget_ = new QTabWidget;

    tablesTabWidget_->addTab(PVSpreadSheetViewWidget::GetSpreadSheetViewWidget(pvSpreadSheetWidget, sample, getItem()), tr("Table"));

    // -- failed points tab
    if (failedInSampleSize)
    {
      PVSpreadSheetViewWidget * failedPointsTable = new PVSpreadSheetViewWidget(this, PVServerManagerSingleton::Get());
      tablesTabWidget_->addTab(PVSpreadSheetViewWidget::GetSpreadSheetViewWidget(failedPointsTable, failedInputSample_, getItem()), tr("Failed points"));
      if (errorDescription_.getSize())
      {
        PVSpreadSheetViewWidget * errorTable = new PVSpreadSheetViewWidget(this, PVServerManagerSingleton::Get());
        tablesTabWidget_->addTab(PVSpreadSheetViewWidget::GetSpreadSheetViewWidget(errorTable, failedInputSample_, getItem(), errorDescription_), tr("Error messages"));
      }
    }
    // -- not evaluated points tab
    if (notEvalInSampleSize)
    {
      PVSpreadSheetViewWidget * notEvaluatedPointsTable = new PVSpreadSheetViewWidget(this, PVServerManagerSingleton::Get());
      tablesTabWidget_->addTab(PVSpreadSheetViewWidget::GetSpreadSheetViewWidget(notEvaluatedPointsTable, notEvaluatedInputSample_, getItem()), tr("Non-evaluated points"));
    }

    // -- Parallel coordinates plot tab
    if (failedInSampleSize)
    {
      PVParCooViewWidget * cobwebWidget = new PVParCooViewWidget(this, PVServerManagerSingleton::Get());

      // input sample + failed input sample
      Sample succeedAndFailedInS(inSample);
      succeedAndFailedInS.add(failedInputSample_);

      Sample succeedAndFailedInSRank(succeedAndFailedInS.rank() / succeedAndFailedInS.getSize());

      // add a status column
      // 0. : failed point
      // 1. : succeeded point
      Sample statusColumnSample(inSampleSize, Point(1, 1.0));
      statusColumnSample.add(Sample(failedInSampleSize, 1));
      succeedAndFailedInS.stack(statusColumnSample);
      succeedAndFailedInSRank.stack(statusColumnSample);

      // set columns name
      Description desc(inSample.getDescription());
      desc.add(tr("Status\n0: failed; 1: ok").toUtf8().constData());
      succeedAndFailedInS.setDescription(desc);
      succeedAndFailedInSRank.setDescription(desc);

      cobwebWidget->setData(succeedAndFailedInSRank);
      cobwebWidget->setAxisToShow(desc);

      // cobweb setting widget
      MultiPlotSettingWidget * cobwebSettingWidget = new MultiPlotSettingWidget(cobwebWidget, succeedAndFailedInS, succeedAndFailedInSRank, this);

      tablesTabWidget_->addTab(new WidgetBoundToDockWidget(cobwebWidget, cobwebSettingWidget, this), tr("Parallel coordinates plot"));
    }

    // -- scatter plots tab
    const bool canBuildScatterPlot = (inSampleSize > 1 &&
                                      (failedInSampleSize == 0 || failedInSampleSize > 1) &&
                                      (notEvalInSampleSize == 0 || notEvalInSampleSize > 1));
    Collection<Sample> samples;
    // if one representation has only one point => paraview error => segfault
    if (canBuildScatterPlot)
    {
      // input sample
      samples.add(inSample);
      PVXYChartViewWidget * sampleScatterPlotWidget = new PVXYChartViewWidget(this, PVServerManagerSingleton::Get());
      // Okabe-Ito palette: bluish-green for evaluated, vermillion for failed, grey for non-evaluated
      sampleScatterPlotWidget->setData(inSample, QColor("#009E73"));
      sampleScatterPlotWidget->setRepresentationLabels(QVector<QString>(inSampleDim, tr("Evaluated points")).toList(), 0);
      // failed input sample
      if (failedInSampleSize)
      {
        samples.add(failedInputSample_);
        sampleScatterPlotWidget->setData(failedInputSample_, QColor("#D55E00"));
        sampleScatterPlotWidget->setRepresentationLabels(QVector<QString>(inSampleDim, tr("Failed points")).toList(), 1);
      }
      // not evaluated points
      if (notEvalInSampleSize)
      {
        samples.add(notEvaluatedInputSample_);
        sampleScatterPlotWidget->setData(notEvaluatedInputSample_, QColor("#999999"));
        sampleScatterPlotWidget->setRepresentationLabels(QVector<QString>(inSampleDim, tr("Non-evaluated points")).toList(), failedInSampleSize > 0 ? 2 : 1);
      }
      sampleScatterPlotWidget->setAxisTitles(inputNames_, inAxisTitles_);

      // samples rank
      // allInputsSample : input sample + failed input sample + not evaluated input sample
      Sample allInputsSample(inSample);
      if (failedInSampleSize)
        allInputsSample.add(failedInputSample_);
      if (notEvalInSampleSize)
        allInputsSample.add(notEvaluatedInputSample_);

      // allInputsSample rank
      const Sample allInputsSampleRank(allInputsSample.rank() / allInputsSample.getSize());

      Collection<Sample> rankSamples;
      rankSamples.add(Sample(allInputsSampleRank, 0, inSampleSize));
      if (failedInSampleSize)
        rankSamples.add(Sample(allInputsSampleRank, inSampleSize, inSampleSize + failedInSampleSize));
      if (notEvalInSampleSize)
        rankSamples.add(Sample(allInputsSampleRank, inSampleSize + failedInSampleSize, allInputsSampleRank.getSize()));

      // scatter plots setting widget
      ScatterSettingWidget * inSampleSettingWidget = new ScatterSettingWidget(sampleScatterPlotWidget, samples, rankSamples, this);

      tablesTabWidget_->addTab(new WidgetBoundToDockWidget(sampleScatterPlotWidget, inSampleSettingWidget, this), tr("Scatter plot"));
    }

    tabWidget_->addTab(tablesTabWidget_, tr("Table"));

  }

  // if only one variable or if only one point : do not need the following graphs
  if (sample.getDimension() > 1 && sample.getSize() > 1)
    addParaviewPlotWidgetsTabs(pvSpreadSheetWidget, sample);
}


void DataAnalysisWindow::addParaviewPlotWidgetsTabs(PVSpreadSheetViewWidget * pvSpreadSheet, const Sample &sample)
{
  Q_ASSERT(pvSpreadSheet);

  // 1- cobweb tab --------------------------------
  auto * cobwebWidget = new PVParCooViewWidget(this, PVServerManagerSingleton::Get());
  const Sample sampleRank(sample.rank() / static_cast<Scalar>(sample.getSize()));
  cobwebWidget->setData(sampleRank);
  // the variables are automatically sorted : use setAxisToShow with the order of the sample
  cobwebWidget->setAxisToShow(sample.getDescription());

  // setting widget
  auto * cobwebSettingWidget = new MultiPlotSettingWidget(cobwebWidget, sample, sampleRank, this);

  tabWidget_->addTab(new WidgetBoundToDockWidget(cobwebWidget, cobwebSettingWidget, this), tr("Parallel coordinates plot"));

  // 2- plot matrix tab --------------------------------
  auto * pvmatrixWidget = new PVMatrixPlotViewWidget(this, PVServerManagerSingleton::Get());
  pvmatrixWidget->setData(sampleRank);
  // the variables are automatically sorted : use setAxisToShow with the order of the sample
  pvmatrixWidget->setAxisToShow(sample.getDescription());

  // setting widget
  auto * matrixSettingWidget = new MultiPlotSettingWidget(pvmatrixWidget, sample, sampleRank, this);
  connect(matrixSettingWidget, &MultiPlotSettingWidget::displayQWTPlotMatrix, [this](bool displayQWT){
    if (displayQWT)
      addPlotMatrixTab();
    else
      removePlotMatrixTab();
  });

  tabWidget_->addTab(new WidgetBoundToDockWidget(pvmatrixWidget, matrixSettingWidget, this), tr("Plot matrix"));

  // 3- scatter plots tab --------------------------------
  // sample
  auto * sampleScatterPlotWidget = new PVXYChartViewWidget(this, PVServerManagerSingleton::Get());
  sampleScatterPlotWidget->PVViewWidget::setData(sample);
  if ((inputNames_ + outputNames_) != (inAxisTitles_ + outAxisTitles_))
    sampleScatterPlotWidget->setAxisTitles(inputNames_ + outputNames_, inAxisTitles_ + outAxisTitles_);

  auto * scatterSettingWidget = new ScatterSettingWidget(sampleScatterPlotWidget,
      sample,
      sampleRank,
      inputNames_,
      outputNames_,
      this);

  tabWidget_->addTab(new WidgetBoundToDockWidget(sampleScatterPlotWidget, scatterSettingWidget, this), tr("Scatter plot"));

  // 4- links model --------------------------------
  pqLinksModel * linksModel = pqApplicationCore::instance()->getLinksModel();

  String aStr = (OSS() << pvSpreadSheet->getProxy() << pvmatrixWidget->getProxy()).str();
  linksModel->addSelectionLink(aStr.c_str(), pvSpreadSheet->getProxy(), pvmatrixWidget->getProxy());
  aStr = (OSS() << cobwebWidget->getProxy() << pvSpreadSheet->getProxy()).str();
  linksModel->addSelectionLink(aStr.c_str(), cobwebWidget->getProxy(), pvSpreadSheet->getProxy());
  aStr = (OSS() << sampleScatterPlotWidget->getProxy() << pvSpreadSheet->getProxy()).str();
  linksModel->addSelectionLink(aStr.c_str(), sampleScatterPlotWidget->getProxy(), pvSpreadSheet->getProxy());
}
#endif


void DataAnalysisWindow::updateVariablesListVisibility(int indexTab)
{
  variablesGroupBox_->setVisible(indexTab == 0 || indexTab == 1);
}

void DataAnalysisWindow::addInputsDimensionRow(QStringList & namesList, QStringList & valuesList) const
{
  const OT::UnsignedInteger inputDimension = designOfExperiment_.getInputSample().getDimension();
  if (!inputDimension)
    return;

  namesList << tr("Number of inputs");
  valuesList << QString::number(inputDimension);
}


void DataAnalysisWindow::addErrorTable()
{
  ExportableTableView * errorTable = new ExportableTableView;
  CustomStandardItemModel* errorTableModel = new CustomStandardItemModel(failedInputSample_.getSize() + 1, failedInputSample_.getDimension() + 2, errorTable);
  errorTable->setModel(errorTableModel);

  // header
  for (UnsignedInteger j = 0; j < failedInputSample_.getDimension(); ++j)
    errorTableModel->setNotEditableHeaderItem(0, j + 1, failedInputSample_.getDescription()[j].c_str());
  errorTableModel->setNotEditableHeaderItem(0, 0, tr("Row ID"));
  errorTableModel->setNotEditableHeaderItem(0, failedInputSample_.getDimension() + 1, tr("Error message"));

  // Error Desc
  for (UnsignedInteger i = 0; i < failedInputSample_.getSize(); ++i)
  {
    for (UnsignedInteger j = 0; j < failedInputSample_.getDimension(); ++j)
      errorTableModel->setNotEditableItem(i + 1, j + 1, failedInputSample_[i][j]);
    errorTableModel->setNotEditableItem(i + 1, failedInputSample_.getDimension() + 1, errorDescription_[i].c_str());
    errorTableModel->setNotEditableItem(i + 1, 0, i);
  }

  errorTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  tablesTabWidget_->addTab(errorTable, tr("Error messages"));
}
}
