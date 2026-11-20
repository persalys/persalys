//                                               -*- C++ -*-
/**
 *  @brief QWidget for the inference results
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
#include "persalys/InferenceResultWidget.hxx"

#include "persalys/BaseTools.hxx"
#include "persalys/InferenceAnalysis.hxx"
#include "persalys/ResizableStackedWidget.hxx"
#include "persalys/RadioButtonDelegate.hxx"
#include "persalys/WidgetBoundToDockWidget.hxx"
#include "persalys/TranslationManager.hxx"
#include "persalys/DistributionDictionary.hxx"
#include "persalys/FileTools.hxx"

#include <openturns/VisualTest.hxx>
#include <openturns/FiniteDiscreteDistribution.hxx>
#include <openturns/Histogram.hxx>

#include <QVBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QDesktopServices>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>

using namespace OT;

namespace PERSALYS
{

InferenceResultWidget::InferenceResultWidget(const bool displayPDF_QQPlot, QWidget* parent)
  : QWidget(parent)
  , displayPDF_QQPlot_(displayPDF_QQPlot)
{
  buildInterface();
}


void InferenceResultWidget::buildInterface()
{
  auto * mainLayout = new QHBoxLayout(this);

  // only the left column (size/distributions table) scrolls: the tab widget
  // with the graphs is added directly to mainLayout below, so it is never
  // pushed down or clipped by an outer scrollbar
  leftScrollArea_   = new QScrollArea;
  auto * leftWidget = new QWidget;
  auto * leftLayout = new QVBoxLayout(leftWidget);
  leftScrollArea_->setWidgetResizable(true);
  leftScrollArea_->setWidget(leftWidget);
  // keep the left column at the width of its content (+ margin): all the
  // extra horizontal space goes to the graphs on the right
  leftScrollArea_->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Expanding);

  // -- sizes table
  auto * sizeGroupBox = new QGroupBox(tr("Sample size"));
  sizeGroupBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  auto * sizeGroupBoxLayout = new QVBoxLayout(sizeGroupBox);
  sizeTable_ = new ParametersTableView(QStringList{tr("Orignal sample size"), tr("Marginal sample size")}, QStringList{"",""}, true, true);
  sizeGroupBoxLayout->addWidget(sizeTable_);
  leftLayout->addWidget(sizeGroupBox, 0, Qt::AlignLeft);

  // -- distributions table
  auto * distGroupBox = new QGroupBox(tr("Distributions"));
  auto * distGroupBoxLayout = new QVBoxLayout(distGroupBox);

  // --- table view
  distTableView_ = new ExportableTableView;

  auto * delegate = new RadioButtonDelegate(2, distTableView_);
  distTableView_->setItemDelegateForColumn(0, delegate);
  distTableView_->setSelectionMode(QAbstractItemView::NoSelection);
  distTableView_->verticalHeader()->hide();
  distTableView_->horizontalHeader()->hide();

  connect(distTableView_, &ExportableTableView::clicked, this, &InferenceResultWidget::updateParametersTable);
  connect(distTableView_, &ExportableTableView::clicked, this, &InferenceResultWidget::updateGraphs);
  connect(distTableView_, &ExportableTableView::clicked, this, &InferenceResultWidget::updateRadioButtonsDistributionTable);

  // --- table model
  distTableModel_ = new CustomStandardItemModel(0, 4, distTableView_);
  distTableView_->setModel(distTableModel_);

  distGroupBoxLayout->addWidget(distTableView_);

  distGroupBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  leftLayout->addWidget(distGroupBox, 0, Qt::AlignLeft);
  leftLayout->addStretch();

  mainLayout->addWidget(leftScrollArea_);

  // -- distribution parameters table
  // --- table view
  distParamTableView_ = new CopyableTableView;
  distParamTableView_->horizontalHeader()->hide();
  distParamTableView_->verticalHeader()->hide();
  distParamTableView_->setTabKeyNavigation(false);

  // --- table model
  distParamTableModel_ = new CustomStandardItemModel(4, 2, distParamTableView_);
  distParamTableView_->setModel(distParamTableModel_);

  pdfPlot_ = new PlotWidget(tr("distributionPDF"));

  // -- pdf/cdf qqPlot
  if (displayPDF_QQPlot_)
  {
    tabWidget_ = new QTabWidget;

    auto * scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);

    // tab PDF/CDF
    auto * pdf_cdfStackedWidget = new ResizableStackedWidget;

    // --- pdf
    pdf_cdfStackedWidget->addWidget(pdfPlot_);
    // --- cdf
    cdfPlot_ = new PlotWidget(tr("distributionCDF"));
    pdf_cdfStackedWidget->addWidget(cdfPlot_);
    // --- quantile function
    quantilePlot_ = new PlotWidget(tr("distributionQuantile"));
    pdf_cdfStackedWidget->addWidget(quantilePlot_);
    // --- survival function
    survPlot_ = new PlotWidget(tr("survivalFunction"));
    pdf_cdfStackedWidget->addWidget(survPlot_);
    // --- GraphConfigurationWidget
    QVector<PlotWidget*> listpdf_cdfPlot;
    listpdf_cdfPlot.append(pdfPlot_);
    listpdf_cdfPlot.append(cdfPlot_);
    listpdf_cdfPlot.append(quantilePlot_);
    listpdf_cdfPlot.append(survPlot_);
    pdf_cdfPlotSettingWidget_ = new PDFGraphSetting(listpdf_cdfPlot, PDFGraphSetting::Distribution, this);
    connect(pdf_cdfPlotSettingWidget_, &PDFGraphSetting::currentPlotChanged, pdf_cdfStackedWidget, &ResizableStackedWidget::setCurrentIndex);

    scrollArea->setWidget(new WidgetBoundToDockWidget(pdf_cdfStackedWidget, pdf_cdfPlotSettingWidget_, this));
    tabWidget_->addTab(scrollArea, tr("Distribution"));

    // tab QQ plot
    scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    auto * plotWidget = new WidgetBoundToDockWidget(this);
    auto * plotWidgetLayout = new QVBoxLayout(plotWidget);

    auto * infoQQPlotButton = new DocumentationToolButton("theory/data_analysis/graphical_fitting_test.html", FileTools::docOT);
    plotWidgetLayout->addWidget(infoQQPlotButton);

    // --- qq plot
    qqPlot_ = new PlotWidget(tr("qqPlot"));
    plotWidgetLayout->addWidget(qqPlot_, 9);

    qqPlotWarningLabel_ = new ErrorWidget;
    plotWidgetLayout->addWidget(qqPlotWarningLabel_, 1);

    // --- GraphConfigurationWidget
    auto * qqPlotSettingWidget = new SimpleGraphSetting(qqPlot_, this);
    qqPlotSettingWidget->hide();
    plotWidget->setDockWidget(qqPlotSettingWidget);

    scrollArea->setWidget(plotWidget);
    tabWidget_->addTab(scrollArea, tr("Q-Q Plot"));

    // tab Parameters
    scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    auto * paramWidget = new QWidget;
    auto * paramGroupBoxLayout = new QVBoxLayout(paramWidget);
    paramGroupBoxLayout->addWidget(distParamTableView_);
    // button to open the OT documentation
    infoButton_ = new DocumentationToolButton("", FileTools::docOT);
    connect(infoButton_, &DocumentationToolButton::clicked, this, &InferenceResultWidget::openUrl);
    paramGroupBoxLayout->addWidget(infoButton_);
    analysisErrorMessageLabel_ = new ErrorWidget;
    paramGroupBoxLayout->addWidget(analysisErrorMessageLabel_);
    paramGroupBoxLayout->addStretch();

    scrollArea->setWidget(paramWidget);
    tabWidget_->addTab(scrollArea, tr("Parameters"));

    mainLayout->addWidget(tabWidget_, 1);
  }
  else
  {
    auto * paramGroupBox = new QGroupBox(tr("Distribution parameters"));
    auto * paramGroupBoxLayout = new QVBoxLayout(paramGroupBox);
    paramGroupBoxLayout->addWidget(distParamTableView_);
    analysisErrorMessageLabel_ = new ErrorWidget;
    paramGroupBoxLayout->addWidget(analysisErrorMessageLabel_);
    paramGroupBoxLayout->addWidget(pdfPlot_);
    paramGroupBoxLayout->addStretch();
    mainLayout->addWidget(paramGroupBox, 1);
  }
}


void InferenceResultWidget::updateDistributionTable(const double level, const InferenceResult& result, const QString& variableName)
{
  // check
  if (!(distTableModel_ && distTableView_))
    return;
  if (variableName.isEmpty())
    return;

  sizeTable_->setValueAt(0, QString::number(result.getOriginalSampleSize()));
  sizeTable_->setValueAt(1, QString::number(result.getFittingTestResultForVariable(variableName.toStdString()).getValues().getSize()));

  // reset
  distTableModel_->clear();
  analysisErrorMessageLabel_->reset();

  // horizontal header
  distTableModel_->setNotEditableHeaderItem(0, 0, tr("Distribution"));
  distTableModel_->setNotEditableHeaderItem(0, 1, tr("Bayesian\nInformation\nCriterion"));
  distTableModel_->setData(distTableModel_->index(0, 1), tr("Lower BIC value is better"), Qt::ToolTipRole);
  distTableModel_->setNotEditableHeaderItem(1, 2, tr("p-value"));
  distTableModel_->setNotEditableHeaderItem(1, 3, tr("Acceptation") + "\n(" + QString::number(level) + ")");
  distTableView_->setSpan(0, 0, 2, 1);
  distTableView_->setSpan(0, 1, 2, 1);

  // table
  // -- get results of the variable
  currentFittingTestResult_ = result.getFittingTestResultForVariable(variableName.toStdString());
  // check test type and set header title
  QString testName;
  if(currentFittingTestResult_.getTestType() == InferenceAnalysis::Kolmogorov)
    testName = tr("Kolmogorov-Smirnov");
  else
    testName = tr("Lilliefors");
  distTableModel_->setNotEditableHeaderItem(0, 2, testName);
  // BIC values
  Point bicValues(currentFittingTestResult_.getBICResults());
  // number of tests
  const UnsignedInteger nbTests = bicValues.getSize();

  // -- sort indices list
  Indices indices(nbTests);
  if (nbTests > 1)
  {
    indices.fill();
    std::sort(std::begin(indices),
              std::end(indices),
              [&](UnsignedInteger i1, UnsignedInteger i2)
    {
      return bicValues[i1] < bicValues[i2];
    });
  }

  // -- fill table
  for (UnsignedInteger i = 0; i < nbTests; ++i)
  {
    const int cellRow = i + 2; // because of 2 rows of titles
    const QString distName = TranslationManager::GetTranslatedDistributionName(currentFittingTestResult_.getTestedDistributions()[indices[i]].getImplementation()->getClassName());
    distTableModel_->setNotEditableItem(cellRow, 0, distName);
    distTableModel_->setData(distTableModel_->index(cellRow, 0), (int)indices[i], Qt::UserRole);

    if (currentFittingTestResult_.getErrorMessages()[indices[i]].empty())
    {
      distTableModel_->setNotEditableItem(cellRow, 1, bicValues[indices[i]], 3);

      const Scalar pValue = currentFittingTestResult_.getTestResults()[indices[i]].getPValue();
      distTableModel_->setNotEditableItem(cellRow, 2, pValue, 3);

      // if accepted
      if (currentFittingTestResult_.getTestResults()[indices[i]].getBinaryQualityMeasure())
      {
        // Use as background (not foreground): black text on teal gives 6.1:1 contrast (WCAG AA)
        distTableModel_->setNotEditableItem(cellRow, 3, tr("yes"), QColor(), QColor("#009E73"));
      }
      else
      {
        distTableModel_->setNotEditableItem(cellRow, 3, tr("no"), QColor());
      }
    }
    else
    {
      distTableModel_->setNotEditableItem(cellRow, 1, "-");
      distTableModel_->setNotEditableItem(cellRow, 2, "-");
      // Use as background (not foreground): black text on vermillion gives 5.4:1 contrast (WCAG AA)
      distTableModel_->setNotEditableItem(cellRow, 3, tr("failed"), QColor(), QColor("#D55E00"));
    }
  }
  // -- update parameters table
  const int firstDistIndex = 0 + 2; // because of the 2 rows of titles
  distTableView_->selectRow(firstDistIndex);
  updateParametersTable(distTableModel_->index(firstDistIndex, 0));
  updateGraphs(distTableModel_->index(firstDistIndex, 0));
  distTableModel_->setData(distTableModel_->index(firstDistIndex, 0), true, Qt::CheckStateRole);

  // resize
  distTableView_->resizeColumnsToContents();
  int titleWidth = distTableView_->horizontalHeader()->sectionSize(2);
  // first: clear item at (0,2) because the text is too wide:
  // resizeColumnsToContents takes into account the text of item at (0,2)
  // to resize the column 2, even if there is a setSpan(0, 2, 1, 2)
  distTableModel_->setItem(0, 2, new QStandardItem);
  distTableView_->resizeToContents();
  const int section2Size = distTableView_->horizontalHeader()->sectionSize(2);
  distTableModel_->setNotEditableHeaderItem(0, 2, testName);
  distTableView_->setSpan(0, 2, 1, 2);
  const int subTitlesWidth = distTableView_->horizontalHeader()->sectionSize(2) + distTableView_->horizontalHeader()->sectionSize(3);
  const int widthCorrection = titleWidth - subTitlesWidth;
  if (widthCorrection > 0)
  {
    // fix the table width: grow the last spanned column (acceptation) so
    // the test name header text is not truncated. Use setFixedWidth (not
    // just setMinimumWidth) because resizeToContents() above already pinned
    // minimum == maximum (via setFixedSize) to the narrower, uncorrected
    // width: bumping only the minimum would conflict with that maximum.
    distTableView_->horizontalHeader()->resizeSection(3, distTableView_->horizontalHeader()->sectionSize(3) + widthCorrection);
    distTableView_->setFixedWidth(distTableView_->minimumWidth() + widthCorrection);
  }
  // fix wrong behavior on Windows
  distTableView_->horizontalHeader()->resizeSection(2, section2Size);

  // keep the distributions table width stable across variables: never shrink
  // below the widest table already displayed, so switching between variables
  // doesn't repeatedly resize the left panel.
  // Use horizontalHeader()->length() (sum of the actual section widths) rather
  // than distTableView_->width(): the widget's width only reflects setFixedWidth()
  // calls above once a layout pass has happened, whereas length() is updated
  // synchronously by resizeSection() and is therefore reliable right away.
  const int verticalHeaderWidth = distTableView_->verticalHeader()->isHidden() ? 0 : distTableView_->verticalHeader()->sizeHint().width();
  const QMargins tableMargins(distTableView_->contentsMargins());
  const int tableContentWidth = distTableView_->horizontalHeader()->length() + verticalHeaderWidth
                                 + tableMargins.left() + tableMargins.right();
  distTableMaxWidth_ = std::max(distTableMaxWidth_, tableContentWidth);
  if (tableContentWidth < distTableMaxWidth_)
  {
    // grow the last column (Acceptation) to absorb the missing width,
    // instead of leaving a blank gap to the right of the table
    const int extra = distTableMaxWidth_ - tableContentWidth;
    distTableView_->horizontalHeader()->resizeSection(3, distTableView_->horizontalHeader()->sectionSize(3) + extra);
    distTableView_->setFixedWidth(distTableMaxWidth_);
  }

  // QScrollArea::sizeHint() is internally capped to a fixed maximum size,
  // so it cannot be relied on (through the size policy) to grow the left
  // panel to fit a wide table: its width must be set explicitly instead,
  // otherwise the widest table ends up clipped behind a scrollbar.
  // This is deferred to the next event loop iteration: right after the very
  // first call, the contained widgets have not been shown/laid out yet and
  // report an undersized sizeHint, which would wrongly freeze the panel
  // width too small (subsequent calls would no longer be able to grow it,
  // since the widest-width tracking above never shrinks it back).
  QTimer::singleShot(0, this, [this]()
  {
    if (leftScrollArea_ && leftScrollArea_->widget())
    {
      const int requiredWidth = leftScrollArea_->widget()->sizeHint().width()
                                 + 2 * leftScrollArea_->frameWidth()
                                 + leftScrollArea_->verticalScrollBar()->sizeHint().width();
      leftScrollArea_->setMinimumWidth(requiredWidth);
      leftScrollArea_->setMaximumWidth(requiredWidth);
    }
  });
}


void InferenceResultWidget::updateRadioButtonsDistributionTable(QModelIndex current)
{
  // check
  if (!distTableModel_ || current.row() < 2)
    return;

  // set CheckStateRole of distTableModel_
  for (int i = 2; i < distTableModel_->rowCount(); ++i)
  {
    if (distTableModel_->index(i, 0).row() == current.row())
      distTableModel_->setData(distTableModel_->index(i, 0), true, Qt::CheckStateRole);
    else
      distTableModel_->setData(distTableModel_->index(i, 0), false, Qt::CheckStateRole);
  }
}


void InferenceResultWidget::updateParametersTable(QModelIndex current)
{
  // check
  if (!(distTableModel_ && distParamTableModel_ && distParamTableView_ && analysisErrorMessageLabel_ && pdfPlot_))
    return;
  if (current.row() < 2)
    return;

  emit currentDistributionChanged();

  // reset
  distParamTableModel_->clear();
  analysisErrorMessageLabel_->reset();

  // if the selected distribution is not valid (failed inference)
  if (current.isValid())
  {
    const QVariant variant = distTableModel_->data(distTableModel_->index(current.row(), 0), Qt::UserRole);
    const int resultIndex = variant.value<int>();
    const String testResultMessage = currentFittingTestResult_.getErrorMessages()[resultIndex];
    if (!testResultMessage.empty())
    {
      analysisErrorMessageLabel_->setMessage(QString::fromUtf8(testResultMessage.c_str()), ErrorWidget::Error, false, !displayPDF_QQPlot_);
      distParamTableView_->hide();
      if (infoButton_)
        infoButton_->hide();
      return;
    }
  }

  // if the distribution is valid
  distParamTableView_->show();
  if (infoButton_)
    infoButton_->show();

  if (currentFittingTestResult_.getParamConfidenceInterval().getSize())
    distParamTableModel_->setColumnCount(4);
  else
    distParamTableModel_->setColumnCount(2);

  // fill table
  // -- used font for titles
  QFont font;
  font.setBold(true);

  Distribution distribution;
  int row = -1;


  if (current.isValid())
  {
    // -- get distribution
    const QVariant variant = distTableModel_->data(distTableModel_->index(current.row(), 0), Qt::UserRole);
    distribution = currentFittingTestResult_.getTestedDistributions()[variant.value<int>()];
    const auto histogram = dynamic_cast<Histogram*>(distribution.getImplementation().get());

    // -- set parameters
    distParamTableModel_->setNotEditableItem(++row, 0, tr("Parameters"));
    distParamTableView_->setSpan(row, 0, 1, 2);
    if (currentFittingTestResult_.getParamConfidenceInterval().getSize())
    {
      distParamTableView_->setSpan(row, 2, 1, 2);
      distParamTableModel_->setNotEditableItem(row, 2, tr("Parameters\nconfidence interval"));
    }
    distParamTableModel_->setData(distParamTableModel_->index(row, 0), font, Qt::FontRole);

    const PointWithDescription parameters = DistributionDictionary::GetParametersCollection(distribution)[0];
    if (histogram)
    {
      for (UnsignedInteger i = 0 ; i < 3 ; ++i)
      {
        const QString param(TranslationManager::GetTranslatedDistributionParameterName(parameters.getDescription()[i]));
        distParamTableModel_->setNotEditableHeaderItem(++row, 0, param);
        if (i == 0)
          distParamTableModel_->setNotEditableItem(row, 1, histogram->getFirst());
        else if (i == 1)
          distParamTableModel_->setNotEditableItem(row, 1, Parameters::GetOTPointStr(histogram->getWidth()).c_str());
        else
          distParamTableModel_->setNotEditableItem(row, 1, Parameters::GetOTPointStr(histogram->getHeight()).c_str());
      }
    }
    else
    {
      for (UnsignedInteger i = 0; i < parameters.getSize(); ++i)
      {
        const QString param(TranslationManager::GetTranslatedDistributionParameterName(parameters.getDescription()[i]));
        distParamTableModel_->setNotEditableHeaderItem(++row, 0, param);
        distParamTableModel_->setNotEditableItem(row, 1, parameters[i]);
        if (currentFittingTestResult_.getParamConfidenceInterval().getSize())
        {
          const Interval paramBounds = currentFittingTestResult_.getParamConfidenceInterval()[variant.value<int>()];
          distParamTableModel_->setNotEditableItem(row, 2, paramBounds.getLowerBound()[i]);
          distParamTableModel_->setNotEditableItem(row, 3, paramBounds.getUpperBound()[i]);
        }
      }
    }
  }
  distParamTableModel_->setNotEditableItem(++row, 0, tr("Moments"));
  distParamTableView_->setSpan(row, 0, 1, 2);
  distParamTableModel_->setData(distParamTableModel_->index(row, 0), font, Qt::FontRole);

  distParamTableModel_->setNotEditableHeaderItem(++row, 0, tr("Mean"));
  distParamTableModel_->setNotEditableHeaderItem(++row, 0, tr("Standard deviation"));
  distParamTableModel_->setNotEditableHeaderItem(++row, 0, tr("Skewness"));
  distParamTableModel_->setNotEditableHeaderItem(++row, 0, tr("Kurtosis"));

  if (current.isValid())
  {
    row -= 4;

    // -- set moments
    distParamTableModel_->setNotEditableItem(++row, 1, distribution.getMean()[0]);
    distParamTableModel_->setNotEditableItem(++row, 1, distribution.getStandardDeviation()[0]);
    try
    {
      distParamTableModel_->setNotEditableItem(++row, 1, distribution.getSkewness()[0]);
    }
    catch (const std::exception &)
    {
      distParamTableModel_->setNotEditableItem(++row, 1, "-");
    }
    try
    {
      distParamTableModel_->setNotEditableItem(++row, 1, distribution.getKurtosis()[0]);
    }
    catch (const std::exception &)
    {
      distParamTableModel_->setNotEditableItem(++row, 1, "-");
    }
  }
  else
  {
    for (UnsignedInteger i = 0; i < 4; ++i)
      distParamTableModel_->setNotEditableItem(1 + i, 1, "-");
  }
  // resize
  distParamTableView_->resizeToContents();
}


void InferenceResultWidget::updateGraphs(QModelIndex current)
{
  // check
  if (!(current.isValid() && distTableModel_ && currentFittingTestResult_.getValues().getSize() && pdfPlot_))
    return;
  if (current.row() < 2)
    return;

  // reset
  if (pdf_cdfPlotSettingWidget_)
    pdf_cdfPlotSettingWidget_->getCurrentPlotIndex() == 0 ? pdfPlot_->show() : pdfPlot_->hide();
  pdfPlot_->clear();
  if (cdfPlot_ && qqPlot_ && pdf_cdfPlotSettingWidget_)
  {
    pdf_cdfPlotSettingWidget_->getCurrentPlotIndex() == 1 ? cdfPlot_->show() : cdfPlot_->hide();
    cdfPlot_->clear();
    qqPlot_->clear();
  }
  if(quantilePlot_ && pdf_cdfPlotSettingWidget_)
  {
    pdf_cdfPlotSettingWidget_->getCurrentPlotIndex() == 2 ? quantilePlot_->show() : quantilePlot_->hide();
    quantilePlot_->clear();
  }
  if(survPlot_ && pdf_cdfPlotSettingWidget_)
  {
    pdf_cdfPlotSettingWidget_->getCurrentPlotIndex() == 3 ? survPlot_->show() : survPlot_->hide();
    survPlot_->clear();
  }

  // update
  const QVariant variant = distTableModel_->data(distTableModel_->index(current.row(), 0), Qt::UserRole);
  const int resultIndex = variant.value<int>();

  const bool isInferredDistribution = currentFittingTestResult_.getErrorMessages()[resultIndex].empty();

  if (tabWidget_)
  {
    tabWidget_->setTabEnabled(0, isInferredDistribution);
    tabWidget_->setTabEnabled(1, isInferredDistribution);
  }

  if (!isInferredDistribution)
  {
    pdfPlot_->hide();
    return;
  }

  // -- get distribution
  const Distribution distribution = currentFittingTestResult_.getTestedDistributions()[resultIndex];
  const QString distName = TranslationManager::GetTranslatedDistributionName(distribution.getImplementation()->getName());

  // update pdf
  pdfPlot_->plotHistogram(currentFittingTestResult_.getValues());

  pdfPlot_->plotPDFCurve(distribution);
  pdfPlot_->setTitle(tr("PDF") + ": " + distName);

  // update cdf / qqplot
  if (!(cdfPlot_ && qqPlot_))
    return;

  // -- cdf
  cdfPlot_->plotCDFCurve(distribution);

  // -- empirical cdf
  const Sample sample(currentFittingTestResult_.getValues());
  const Scalar xmin = sample.getMin()[0] - 1.0;
  const Scalar xmax = sample.getMax()[0] + 1.0;
  FiniteDiscreteDistribution u(sample);
  const Sample F_nxOT(u.drawCDF(xmin, xmax).getDrawable(0).getData());

  Sample F_nx(0, 2);
  for (UnsignedInteger i = 0; i < F_nxOT.getSize(); ++i)
  {
    F_nx.add(F_nxOT[i]);
    if (i < F_nxOT.getSize() - 1)
    {
      Point interPt(2);
      interPt[0] = F_nxOT(i + 1, 0);
      interPt[1] = F_nxOT(i, 1);
      F_nx.add(interPt);
    }
  }
  cdfPlot_->plotCurve(F_nx, QPen(Qt::blue, 2));

  // compute fitting test statistic : D_n = sup |F_n(x) - F(x)|
  const Sample Fx(distribution.computeCDF(F_nx.getMarginal(0)));
  Sample KSStatistic(2, 2);
  for (UnsignedInteger i = 0; i < F_nx.getSize(); ++i)
  {
    if (std::abs(F_nx(i, 1) - Fx(i, 0)) > std::abs(KSStatistic(0, 1) - KSStatistic(1, 1)))
    {
      KSStatistic(0, 1) = F_nx(i, 1);
      KSStatistic(1, 1) = Fx(i, 0);
      KSStatistic(0, 0) = F_nx(i, 0);
      KSStatistic(1, 0) = F_nx(i, 0);
    }
  }
  cdfPlot_->plotCurve(KSStatistic, QPen(Qt::red, 2));
  QString testName;
  if(currentFittingTestResult_.getTestType() == InferenceAnalysis::Kolmogorov)
    testName = QString(tr("Kolmogorov-Smirnov"));
  else
    testName = QString(tr("Lilliefors"));

  cdfPlot_->setTitle(tr("CDF") + ": " + distName + " ("
                     + testName + " " + tr("statistic=%1)").arg(std::abs(KSStatistic(0, 1) - KSStatistic(1, 1))));

  // -- quantile plot
  if (quantilePlot_)
  {
    quantilePlot_->plotQuantileCurve(distribution);
    quantilePlot_->setTitle(tr("Quantile function") + ": " + distName);
  }

  // -- qq plot
  Sample sampleValues = currentFittingTestResult_.getValues();
  if (sampleValues.getSize() > 10000)
  {
    sampleValues.split(10000);
    qqPlotWarningLabel_->setMessage(tr("Warning: Only the first 10000 points are being displayed."), ErrorWidget::Warning);
  }

  Graph qqPlotGraph(VisualTest::DrawQQplot(sampleValues, distribution));
  qqPlot_->setTitle(tr("Q-Q Plot") + ": " + distName);
  qqPlot_->setAxisTitle(QwtPlot::xBottom, tr("Data quantiles"));
  qqPlot_->setAxisTitle(QwtPlot::yLeft, tr("%1 theoretical quantiles").arg(distName));
  qqPlot_->plotCurve(qqPlotGraph.getDrawable(1).getData(), QPen(Qt::blue, 5), QwtPlotCurve::Dots);
  qqPlot_->plotCurve(qqPlotGraph.getDrawable(0).getData());

  // -- survival function plot
  if(survPlot_)
  {
    survPlot_->plotSurvivalCurve(distribution);
    const Sample S_nxOT(u.drawSurvivalFunction(xmin, xmax).getDrawable(0).getData());
    Sample S_nx(0, 2);
    for (UnsignedInteger i = 0; i < S_nxOT.getSize(); ++i)
    {
      S_nx.add(S_nxOT[i]);
      if (i < S_nxOT.getSize() - 1)
      {
        Point interPt(2);
        interPt[0] = S_nxOT(i + 1, 0);
        interPt[1] = S_nxOT(i, 1);
        S_nx.add(interPt);
      }
    }
    survPlot_->plotCurve(S_nx, QPen(Qt::blue, 2));
    // compute fitting test statistic : D_n = sup |S_n(x) - S(x)|
    const Sample Sx(distribution.computeSurvivalFunction(S_nx.getMarginal(0)));
    KSStatistic = Sample(2, 2);
    for (UnsignedInteger i = 0; i < S_nx.getSize(); ++i)
    {
      if (std::abs(S_nx(i, 1) - Sx(i, 0)) > std::abs(KSStatistic(0, 1) - KSStatistic(1, 1)))
      {
        KSStatistic(0, 1) = S_nx(i, 1);
        KSStatistic(1, 1) = Sx(i, 0);
        KSStatistic(0, 0) = S_nx(i, 0);
        KSStatistic(1, 0) = S_nx(i, 0);
      }
    }
    survPlot_->plotCurve(KSStatistic, QPen(Qt::red, 2));
    survPlot_->setTitle(tr("Survival function") + ": " + distName + " ("
                        + testName + " " + tr("statistic=%1)").arg(std::abs(KSStatistic(0, 1) - KSStatistic(1, 1))));
  }
}


Distribution InferenceResultWidget::getDistribution() const
{
  // check
  if (!(distTableModel_ && distTableView_))
    throw InternalException(HERE) << "Error in InferenceResultWidget::getDistribution";

  // get current distribution
  // loop begins at 2 because the two first rows are the table titles
  QModelIndex selectedDistributionIndex;
  for (int i = 2; i < distTableModel_->rowCount(); ++i)
    if (distTableModel_->data(distTableModel_->index(i, 0), Qt::CheckStateRole).toBool())
      selectedDistributionIndex = distTableModel_->index(i, 0);

  Distribution distribution;
  if (selectedDistributionIndex.isValid())
  {
    const QVariant variant = distTableModel_->data(selectedDistributionIndex, Qt::UserRole);
    return currentFittingTestResult_.getTestedDistributions()[variant.value<int>()];
  }

  return distribution;
}


bool InferenceResultWidget::isSelectedDistributionValid() const
{
  // check
  if (!(distTableModel_ && distTableView_))
    return false;

  // get current distribution
  // loop begins at 2 because the two first rows are the table titles
  QModelIndex selectedDistributionIndex;
  for (int i = 2; i < distTableModel_->rowCount(); ++i)
    if (distTableModel_->data(distTableModel_->index(i, 0), Qt::CheckStateRole).toBool())
      selectedDistributionIndex = distTableModel_->index(i, 1);

  Q_ASSERT(selectedDistributionIndex.isValid());

  return distTableModel_->data(selectedDistributionIndex) != "-";
}


void InferenceResultWidget::openUrl()
{
  // check
  if (!(distTableModel_ && distTableView_))
    return;

  const String distName = getDistribution().getImplementation()->getClassName();
  const QString link = FileTools::OpenTURNSUrlLink + "user_manual/_generated/openturns." + QString(distName.c_str()) + ".html";

  // open url
  QDesktopServices::openUrl(QUrl(link));
}
}
