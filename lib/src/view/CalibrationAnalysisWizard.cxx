//                                               -*- C++ -*-
/**
 *  @brief QWizardPage to define simulation reliability analysis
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
#include "persalys/CalibrationAnalysisWizard.hxx"

#include "persalys/CalibrationAnalysis.hxx"
#include "persalys/DistributionDictionary.hxx"
#include "persalys/MarginalsWidget.hxx"
#include "persalys/DependenciesWidget.hxx"
#include "persalys/SymbolicPhysicalModel.hxx"
#include "persalys/SpinBoxDelegate.hxx"
#include "persalys/CheckableHeaderView.hxx"
#include "persalys/OptimizationAnalysis.hxx"
#include "persalys/RadioButtonDelegate.hxx"
#include "persalys/LinkableItemDelegate.hxx"
#include "persalys/DocumentationToolButton.hxx"
#include "persalys/StudyTreeViewModel.hxx"
#include "persalys/QtTools.hxx"
#include "persalys/FileTools.hxx"

#include <openturns/Normal.hxx>
#include <openturns/Dirac.hxx>
#include <openturns/NormalCopula.hxx>
#include <openturns/JointDistribution.hxx>
#include <openturns/SymbolicFunction.hxx>
#include <openturns/LeastSquaresProblem.hxx>
#include <openturns/Ceres.hxx>
#include <openturns/PlatformInfo.hxx>

#include <QVBoxLayout>
#include <QRadioButton>
#include <QGroupBox>
#include <QHeaderView>

using namespace OT;

namespace PERSALYS
{

CalibrationIntroPage::CalibrationIntroPage(QWidget * parent)
  : QWizardPage(parent)
{
  setTitle(tr("Calibration parameters"));

  QVBoxLayout * pageLayout = new QVBoxLayout(this);

  // choose the limit state
  QGroupBox * observationsBox = new QGroupBox(tr("Observations"));
  QVBoxLayout * observationsLayout = new QVBoxLayout(observationsBox);

  observationsComboBox_ = new QComboBox;
  observationsLayout->addWidget(observationsComboBox_);
  connect(observationsComboBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CalibrationIntroPage::changeObservationsLabel);
  observationsComboBoxModel_ = new QStandardItemModel(observationsComboBox_);
  observationsComboBox_->setModel(observationsComboBoxModel_);

  observationsLabel_ = new QLabel;
  observationsLayout->addWidget(observationsLabel_);

  pageLayout->addWidget(observationsBox);

  // choose the method
  QGroupBox * methodBox = new QGroupBox(tr("Method"));
  QVBoxLayout * methodLayout = new QVBoxLayout(methodBox);

  methodGroup_ = new QButtonGroup(this);


  // - Linear least squares
  QRadioButton * linearLeastSquaresButton = new QRadioButton(tr("Linear least squares"));
  registerField("linearLeastSquaresButton", linearLeastSquaresButton);
  linearLeastSquaresButton->setChecked(true);
  methodGroup_->addButton(linearLeastSquaresButton, CalibrationIntroPage::LinearLeastSquares);
  methodLayout->addWidget(linearLeastSquaresButton);

  // - Nonlinear least squares
  QRadioButton * nonLinearLeastSquaresButton = new QRadioButton(tr("Nonlinear least squares"));
  registerField("nonLinearLeastSquaresButton", nonLinearLeastSquaresButton);
  methodGroup_->addButton(nonLinearLeastSquaresButton, CalibrationIntroPage::NonlinearLeastSquares);
  methodLayout->addWidget(nonLinearLeastSquaresButton);

  // - Linear Gaussian
  QRadioButton * linearGaussianButton = new QRadioButton(tr("Linear Gaussian"));
  registerField("linearGaussianButton", linearGaussianButton);
  methodGroup_->addButton(linearGaussianButton, CalibrationIntroPage::LinearGaussian);
  methodLayout->addWidget(linearGaussianButton);

  // - Nonlinear Gaussian
  QRadioButton * nonLinearGaussianButton = new QRadioButton(tr("Nonlinear Gaussian") + " (3DVAR)");
  registerField("nonLinearGaussianButton", nonLinearGaussianButton);
  methodGroup_->addButton(nonLinearGaussianButton, CalibrationIntroPage::NonlinearGaussian);
  methodLayout->addWidget(nonLinearGaussianButton);

  connect(methodGroup_, static_cast<void(QButtonGroup::*)(QAbstractButton *)>(&QButtonGroup::buttonClicked), [ = ](QAbstractButton * button)
  {
    emit methodChanged(methodGroup_->id(button));
  });

  pageLayout->addWidget(methodBox);
}

void CalibrationIntroPage::initialize(const Analysis& analysis, QList<DesignOfExperiment> observationsList)
{
  // limit state
  for (int i = 0; i < observationsList.count(); ++i)
  {
    QStandardItem * item = new QStandardItem(observationsList[i].getName().c_str());
    item->setData(QVariant::fromValue(observationsList[i]));
    observationsComboBoxModel_->appendRow(item);
  }
  const CalibrationAnalysis * analysis_ptr = dynamic_cast<const CalibrationAnalysis*>(analysis.getImplementation().get());

  if (!analysis_ptr)
    return;

  // method
  const String methodName = analysis_ptr->getMethodName();
  const Description names(CalibrationAnalysis::GetMethodNames());
  const Description::const_iterator it = std::find(names.begin(), names.end(), methodName);
  const UnsignedInteger index = it - names.begin();
  methodGroup_->button(index)->click();
}


DesignOfExperiment CalibrationIntroPage::getObservations() const
{
  const int itemRow = observationsComboBox_->currentIndex();
  if (itemRow < 0)
    return DesignOfExperiment();

  const QVariant variant = observationsComboBoxModel_->item(itemRow)->data();
  if (variant.canConvert<DesignOfExperiment>())
    return variant.value<DesignOfExperiment>();
  return DesignOfExperiment();
}


int CalibrationIntroPage::getMethodId() const
{
  return methodGroup_->checkedId();
}


void CalibrationIntroPage::changeObservationsLabel(int index)
{
  if (index < 0)
    return;

  const QVariant variant = observationsComboBoxModel_->item(index)->data();
  if (variant.canConvert<DesignOfExperiment>())
  {
    const DesignOfExperiment observations(variant.value<DesignOfExperiment>());
    emit observationsChanged(observations);
    QString text(tr("Observed variables") + " : " );
    text += observations.getSample().getDescription().__str__().c_str();
    text += "\n" + tr("Number of observations") + " : " + QString::number(observations.getSample().getSize());
    observationsLabel_->setText(text);
  }
}


// -----------------------------------------------------


CalibrationReferencePointPage::CalibrationReferencePointPage(QWidget *parent)
  : QWizardPage(parent)
{
  setSubTitle(tr("Choose the input variables to calibrate and define the reference point of the algorithm"));
  QVBoxLayout * pageLayout = new QVBoxLayout(this);

  QGridLayout * labelsLayout = new QGridLayout;
  labelsLayout->addWidget(new QLabel(tr("Number of inputs to calibrate") + " : "), 0, 0);
  calibratedLabel_ = new QLabel;
  labelsLayout->addWidget(calibratedLabel_, 0, 1, Qt::AlignLeft);
  pageLayout->addLayout(labelsLayout);
  labelsLayout->setColumnStretch(2, 1);

  tableView_ = new ExportableTableView;
  tableView_->setEditTriggers(QTableView::AllEditTriggers);
  // table header view
  CheckableHeaderView * outputTableHeaderView = new CheckableHeaderView;
  outputTableHeaderView->setStretchLastSection(true);
  tableView_->setHorizontalHeader(outputTableHeaderView);
  // spinbox delegate column 2
  SpinBoxDelegate * spinBoxDelegate = new SpinBoxDelegate(tableView_);
  spinBoxDelegate->setSpinBoxType(SpinBoxDelegate::doubleValue);
  tableView_->setItemDelegateForColumn(2, spinBoxDelegate);
  tableView_->setSelectionMode(QAbstractItemView::NoSelection);
  tableModel_ = new CalibrationTableModel(tableView_);
  connect(tableModel_, &CalibrationTableModel::modelChanged, this, &CalibrationReferencePointPage::modelChanged);
  connect(tableModel_, &CalibrationTableModel::modelChanged, [ = ](const PhysicalModel & model)
  {
    calibratedLabel_->setText(QString::number(model.getStochasticInputNames().getSize()));
  });
  tableView_->setModel(tableModel_);
  pageLayout->addWidget(tableView_, 0, Qt::AlignTop);

  errorMessageWidget_ = new ErrorWidget;
  connect(tableModel_, &CalibrationTableModel::modelChanged, errorMessageWidget_, &ErrorWidget::reset);
  pageLayout->addWidget(errorMessageWidget_, 0, Qt::AlignBottom);
}


void CalibrationReferencePointPage::updateData(const PhysicalModel &model)
{
  tableModel_->updateData(model);
  tableView_->resizeColumnsToContents();
  calibratedLabel_->setText(QString::number(model.getStochasticInputNames().getSize()));

  // resize table
  // if too many variables: no fixed height + use scrollbar
  if (tableView_->model()->rowCount() < RowNumberToScrollTable)
  {
    tableView_->resizeWithOptimalHeight();
  }
}


PointWithDescription CalibrationReferencePointPage::getFixedValues() const
{
  return tableModel_->getFixedValues();
}


PointWithDescription CalibrationReferencePointPage::getCalibratedInputs() const
{
  return tableModel_->getCalibratedInputs();
}


bool CalibrationReferencePointPage::validatePage()
{
  // check
  if (!tableModel_->getCalibratedInputs().getSize())
  {
    errorMessageWidget_->setMessage(tr("Define at least a variable to calibrate"), ErrorWidget::MessageType::Error, false, false);
    return false;
  }

  return QWizardPage::validatePage();
}

// -----------------------------------------------------


CalibrationDistributionPage::CalibrationDistributionPage(const QString &title, const QString &subTitle, QWidget *parent)
  : QWizardPage(parent)
{
  setTitle(title);
  setSubTitle(subTitle);
  QVBoxLayout * pageLayout = new QVBoxLayout(this);

  MarginalsWidget * marginalsWidget = new MarginalsWidget(model_, this);
  DependenciesWidget * dependenciesWidget = new DependenciesWidget(model_, this);
  QTabWidget * distTab = new QTabWidget;

  // First Tab: marginals
  distTab->addTab(marginalsWidget, tr("Marginals"));

  // Second Tab: dependencies
  distTab->addTab(dependenciesWidget, tr("Dependence"));
  connect(marginalsWidget, &MarginalsWidget::updateDependenciesRequested, dependenciesWidget, &DependenciesWidget::updateWidgets);
  connect(this, &CalibrationDistributionPage::updateWidgetRequested, marginalsWidget, &MarginalsWidget::updateProbabilisticModel);
  connect(this, &CalibrationDistributionPage::updateWidgetRequested, dependenciesWidget, &DependenciesWidget::updateWidgets);

  pageLayout->addWidget(distTab);
}


void CalibrationDistributionPage::updateData(const PhysicalModel &model)
{
  InputCollection inputs;
  for (UnsignedInteger i = 0; i < model.getInputDimension(); ++i)
    if (model.getInputs()[i].isStochastic())
      inputs.add(model.getInputs()[i]);
  model_.setInputs(inputs);

  if (!model.getDistribution().hasIndependentCopula())
  {
    for (UnsignedInteger i = 0; i < model.getCopulaCollection().getSize(); ++i)
      if (model.getCopulaCollection()[i].getImplementation()->getClassName() != "IndependentCopula")
        model_.addCopula(model.getCopulaCollection()[i].getDescription(), model.getCopulaCollection()[i]);
  }
  emit updateWidgetRequested();
}


Distribution CalibrationDistributionPage::getDistribution() const
{
  Distribution distribution(model_.getDistribution());
  if (distribution.getDimension() == model_.getStochasticInputNames().getSize())
    distribution.setDescription(model_.getStochasticInputNames());
  return distribution;
}

// -----------------------------------------------------


CalibrationParametersPage::CalibrationParametersPage(QWidget *parent)
  : QWizardPage(parent)
{
  buildInterface();
}


void CalibrationParametersPage::buildInterface()
{
  setTitle(tr("Parameters"));

  QVBoxLayout * pageLayout = new QVBoxLayout(this);

  // confidence interval
  QGroupBox * ciGroup = new QGroupBox(tr("Confidence interval of the posterior distribution"));
  QVBoxLayout * ciGroupLayout = new QVBoxLayout(ciGroup);

  QHBoxLayout * ciLengthLayout = new QHBoxLayout;
  QLabel * ciLengthLabel = new QLabel(tr("Confidence interval length"));
  ciLengthLayout->addWidget(ciLengthLabel);
  ciLengthSpinbox_ = new DoubleSpinBox;
  ciLengthSpinbox_->setRange(0.0, 0.99);
  ciLengthSpinbox_->setSingleStep(0.01);
  ciLengthLayout->addWidget(ciLengthSpinbox_, 1, Qt::AlignLeft);
  ciGroupLayout->addLayout(ciLengthLayout);

  bootStrapWidget_ = new QWidget;
  QGridLayout * bootStrapLayout = new QGridLayout(bootStrapWidget_);
  bootStrapLayout->setContentsMargins(0, 0, 0, 0);
  bootstrapCheckBox_ = new QCheckBox(bootStrapWidget_);
  bootStrapLayout->addWidget(bootstrapCheckBox_, 0, 0);
  bootStrapLayout->addWidget(new QLabel(tr("Estimation by Bootstrap resampling")), 0, 1);

  QHBoxLayout * sampleSizeLayout = new QHBoxLayout;
  QLabel * sampleSizeLabel = new QLabel(tr("Sample size"));
  sampleSizeLayout->addWidget(sampleSizeLabel);
  bootStrapSizeSpinBox_ = new UIntSpinBox;
  bootStrapSizeSpinBox_->setMinimum(1);
  bootStrapSizeSpinBox_->setSingleStep(5);
  connect(bootstrapCheckBox_, &QCheckBox::clicked, bootStrapSizeSpinBox_, &UIntSpinBox::setEnabled);
  sampleSizeLayout->addWidget(bootStrapSizeSpinBox_);
  bootStrapLayout->addLayout(sampleSizeLayout, 1, 1);

  bootStrapLayout->setColumnStretch(2, 1);
  ciGroupLayout->addWidget(bootStrapWidget_);

  pageLayout->addWidget(ciGroup);

  // optimization stopping criteria --------------------
  CollapsibleGroupBox * optimGroup = new CollapsibleGroupBox;
  optimGroup->setTitle(tr("Optimization stopping criteria"));
  stoppingCriteriaLayout_ = new OptimizationStoppingCriteria(optimGroup);
  pageLayout->addWidget(optimGroup);

  // maximum number of evaluations
  maxEvalWidget_ = new QWidget;
  QHBoxLayout * maxEvalLayout = new QHBoxLayout(maxEvalWidget_);
  QLabel * maxEvalLabel = new QLabel(tr("Maximum number of evaluations"));
  maxEvalLabel->setToolTip("= " + tr("Bootstrap_size * optimization_maximum_number_of_evaluations"));
  maxEvalLayout->addWidget(maxEvalLabel);
  maxNbEvalLabel_ = new QLabel;
  maxEvalLayout->addWidget(maxNbEvalLabel_);
  connect(bootStrapSizeSpinBox_, QOverload<double>::of(&UIntSpinBox::valueChanged), this, &CalibrationParametersPage::updateLabel);
  connect(stoppingCriteriaLayout_->getEvaluationSpinBox(), QOverload<double>::of(&UIntSpinBox::valueChanged), this, &CalibrationParametersPage::updateLabel);
  maxEvalLayout->setContentsMargins(0, 0, 0, 0);
  maxEvalLayout->addStretch();
  pageLayout->addWidget(maxEvalWidget_);
  connect(bootstrapCheckBox_, &QCheckBox::clicked, maxEvalWidget_, &QWidget::setVisible);
}


void CalibrationParametersPage::initialize(const Analysis &analysis)
{
  const CalibrationAnalysis * analysis_ptr = dynamic_cast<const CalibrationAnalysis*>(analysis.getImplementation().get());

  if (!analysis_ptr)
    return;

  OptimizationAlgorithm solver = analysis_ptr->getOptimizationAlgorithm();

  // initialize widgets
  const UnsignedInteger BSsize = analysis_ptr->getBootStrapSize();
  ciLengthSpinbox_->setValue(analysis_ptr->getConfidenceIntervalLength());
  bootstrapCheckBox_->setChecked(BSsize > 0);
  bootStrapSizeSpinBox_->setEnabled(BSsize > 0);
  bootStrapSizeSpinBox_->setValue(BSsize > 0 ? BSsize : 100);
  maxEvalWidget_->setVisible(BSsize > 0);

  stoppingCriteriaLayout_->initialize(solver);
  updateLabel();
}


void CalibrationParametersPage::updateAnalysis(CalibrationAnalysis *analysis_ptr)
{
  analysis_ptr->setConfidenceIntervalLength(ciLengthSpinbox_->value());
  OptimizationAlgorithm optimAlgo(analysis_ptr->getOptimizationAlgorithm());
  stoppingCriteriaLayout_->updateAlgorithm(optimAlgo);
  analysis_ptr->setOptimizationAlgorithm(optimAlgo);
  analysis_ptr->setBootStrapSize(bootstrapCheckBox_->isChecked() ? bootStrapSizeSpinBox_->value() : 0);
}


void CalibrationParametersPage::initializePage()
{
  const bool showOptimWidget = field("nonLinearGaussianButton").toBool() || field("nonLinearLeastSquaresButton").toBool();
  bootStrapWidget_->setVisible(showOptimWidget);
  stoppingCriteriaLayout_->parentWidget()->setVisible(showOptimWidget);
  maxEvalWidget_->setVisible(showOptimWidget && bootstrapCheckBox_->isChecked());
}


void CalibrationParametersPage::updateLabel()
{
  maxNbEvalLabel_->setText(QString::number(bootStrapSizeSpinBox_->value() * stoppingCriteriaLayout_->getEvaluationSpinBox()->value()));
}

// -----------------------------------------------------

CalibrationBoundsTableModel::CalibrationBoundsTableModel(QObject *parent)
  : QAbstractTableModel(parent)
{
}


void CalibrationBoundsTableModel::updateData(const PointWithDescription & calibratedInputs, const Interval & bounds)
{
  beginResetModel();
  names_ = calibratedInputs.getDescription();
  startingPoint_ = Point(calibratedInputs);
  if (bounds.getDimension() == names_.getSize())
  {
    bounds_ = bounds;
  }
  else
  {
    // no bounds by default: unbounded interval around the starting point
    bounds_ = Interval(startingPoint_, startingPoint_);
    bounds_.setFiniteLowerBound(Interval::BoolCollection(names_.getSize(), false));
    bounds_.setFiniteUpperBound(Interval::BoolCollection(names_.getSize(), false));
  }
  endResetModel();
  emit boundsChanged(bounds_);
}


Interval CalibrationBoundsTableModel::getBounds() const
{
  return bounds_;
}


int CalibrationBoundsTableModel::columnCount(const QModelIndex & /*parent*/) const
{
  return 4;
}


int CalibrationBoundsTableModel::rowCount(const QModelIndex & /*parent*/) const
{
  return names_.getSize();
}


QVariant CalibrationBoundsTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
  if (role == Qt::DisplayRole && orientation == Qt::Horizontal)
  {
    switch (section)
    {
      case 0:
        return tr("Name");
      case 1:
        return tr("Starting point");
      case 2:
        return tr("Lower bound");
      case 3:
        return tr("Upper bound");
    }
  }
  return QAbstractTableModel::headerData(section, orientation, role);
}


QVariant CalibrationBoundsTableModel::data(const QModelIndex & index, int role) const
{
  if (!index.isValid() || index.row() >= (int)names_.getSize())
    return QVariant();

  const UnsignedInteger row = index.row();
  if (role == Qt::DisplayRole || role == Qt::EditRole)
  {
    switch (index.column())
    {
      case 0:
        return QString::fromUtf8(names_[row].c_str());
      case 1:
        return QString::number(startingPoint_[row], 'g', StudyTreeViewModel::DefaultSignificantDigits);
      case 2:
      {
        if (bounds_.getFiniteLowerBound()[row] || role == Qt::EditRole)
          return QString::number(bounds_.getLowerBound()[row], 'g', StudyTreeViewModel::DefaultSignificantDigits);
        return "-∞";
      }
      case 3:
      {
        if (bounds_.getFiniteUpperBound()[row] || role == Qt::EditRole)
          return QString::number(bounds_.getUpperBound()[row], 'g', StudyTreeViewModel::DefaultSignificantDigits);
        return "+∞";
      }
      default:
        return QVariant();
    }
  }
  else if (role == Qt::CheckStateRole && (index.column() == 2 || index.column() == 3))
  {
    const bool finite = index.column() == 2 ? (bool)bounds_.getFiniteLowerBound()[row] : (bool)bounds_.getFiniteUpperBound()[row];
    return finite ? Qt::Checked : Qt::Unchecked;
  }
  else if ((role == Qt::ForegroundRole || role == Qt::ToolTipRole) && (index.column() == 2 || index.column() == 3))
  {
    const bool finiteLower = bounds_.getFiniteLowerBound()[row];
    const bool finiteUpper = bounds_.getFiniteUpperBound()[row];
    if (finiteLower && finiteUpper && bounds_.getLowerBound()[row] > bounds_.getUpperBound()[row])
    {
      if (role == Qt::ForegroundRole)
        return QColor(Qt::red);
      return tr("The lower bound must be less than the upper bound");
    }
    const Point point(1, startingPoint_[row]);
    if (!bounds_.getMarginal(row).contains(point))
    {
      if (role == Qt::ForegroundRole)
        return QColor(Qt::red);
      return tr("The interval must contain the starting point");
    }
  }
  return QVariant();
}


Qt::ItemFlags CalibrationBoundsTableModel::flags(const QModelIndex & index) const
{
  Qt::ItemFlags result = QAbstractTableModel::flags(index);
  if (!index.isValid() || index.row() >= (int)names_.getSize())
    return result;
  if (index.column() == 2 || index.column() == 3)
  {
    result |= Qt::ItemIsUserCheckable;
    const bool finite = index.column() == 2 ? (bool)bounds_.getFiniteLowerBound()[index.row()] : (bool)bounds_.getFiniteUpperBound()[index.row()];
    if (finite)
      result |= Qt::ItemIsEditable;
    else
      result &= ~Qt::ItemIsEditable;
  }
  else
  {
    result &= ~Qt::ItemIsEditable;
  }
  return result;
}


bool CalibrationBoundsTableModel::setData(const QModelIndex & index, const QVariant & value, int role)
{
  if (!index.isValid() || index.row() >= (int)names_.getSize())
    return false;
  if (index.column() != 2 && index.column() != 3)
    return false;

  const UnsignedInteger row = index.row();
  if (role == Qt::EditRole)
  {
    if (index.column() == 2)
    {
      Point lowerBound(bounds_.getLowerBound());
      if (lowerBound[row] == value.toDouble())
        return false;
      lowerBound[row] = value.toDouble();
      Interval newInterval(bounds_);
      newInterval.setLowerBound(lowerBound);
      bounds_ = newInterval;
    }
    else
    {
      Point upperBound(bounds_.getUpperBound());
      if (upperBound[row] == value.toDouble())
        return false;
      upperBound[row] = value.toDouble();
      Interval newInterval(bounds_);
      newInterval.setUpperBound(upperBound);
      bounds_ = newInterval;
    }
  }
  else if (role == Qt::CheckStateRole)
  {
    Interval::BoolCollection finiteBounds(index.column() == 2 ? bounds_.getFiniteLowerBound() : bounds_.getFiniteUpperBound());
    if ((bool)finiteBounds[row] == value.toBool())
      return false;
    finiteBounds[row] = value.toBool();
    Interval newInterval(bounds_);
    if (index.column() == 2)
      newInterval.setFiniteLowerBound(finiteBounds);
    else
      newInterval.setFiniteUpperBound(finiteBounds);
    bounds_ = newInterval;
    emit dataChanged(this->index(row, 0), this->index(row, 3));
  }
  else
  {
    return false;
  }
  emit boundsChanged(bounds_);
  emit dataChanged(index, index);
  return true;
}

// -----------------------------------------------------

CalibrationBoundsPage::CalibrationBoundsPage(QWidget *parent)
  : QWizardPage(parent)
{
  setTitle(tr("Parameter bounds"));
  setSubTitle(tr("Define the bounds of the parameters to calibrate. Uncheck a bound to leave the parameter unbounded."));

  QVBoxLayout * pageLayout = new QVBoxLayout(this);

  tableView_ = new ExportableTableView;
  tableView_->setEditTriggers(QTableView::AllEditTriggers);
  // spinbox delegate columns 2-3
  SpinBoxDelegate * spinBoxDelegate = new SpinBoxDelegate(true, tableView_);
  spinBoxDelegate->setSpinBoxType(SpinBoxDelegate::doubleValue);
  tableView_->setItemDelegateForColumn(2, spinBoxDelegate);
  tableView_->setItemDelegateForColumn(3, spinBoxDelegate);
  tableView_->setSelectionMode(QAbstractItemView::NoSelection);
  tableModel_ = new CalibrationBoundsTableModel(tableView_);
  connect(tableModel_, &CalibrationBoundsTableModel::boundsChanged, this, &CalibrationBoundsPage::boundsChanged);
  tableView_->setModel(tableModel_);
  pageLayout->addWidget(tableView_, 0, Qt::AlignTop);

  errorWidget_ = new ErrorWidget;
  pageLayout->addWidget(errorWidget_, 0, Qt::AlignBottom);
}


void CalibrationBoundsPage::updateData(const PointWithDescription & calibratedInputs, const Interval & bounds)
{
  errorWidget_->reset();
  tableModel_->updateData(calibratedInputs, bounds);
  tableView_->resizeColumnsToContents();
  if (tableModel_->rowCount() < RowNumberToScrollTable)
    tableView_->resizeWithOptimalHeight();
}


Interval CalibrationBoundsPage::getBounds() const
{
  return tableModel_->getBounds();
}


bool CalibrationBoundsPage::validatePage()
{
  const Interval bounds(getBounds());
  for (UnsignedInteger i = 0; i < bounds.getDimension(); ++ i)
  {
    if (bounds.getMarginal(i).isEmpty())
    {
      errorWidget_->setFramelessErrorMessage(tr("The lower bounds must be less than the upper bounds"));
      return false;
    }
    if (!bounds.getMarginal(i).contains(Point(1, tableModel_->data(tableModel_->index(i, 1), Qt::EditRole).toDouble())))
    {
      errorWidget_->setFramelessErrorMessage(tr("The interval must contain the starting point"));
      return false;
    }
  }
  return QWizardPage::validatePage();
}

// -----------------------------------------------------

static LeastSquaresProblem BuildCalibrationProblem(const UnsignedInteger dim, const Interval & bounds)
{
  // dummy residual function with the right input dimension and as many
  // outputs as inputs as least-squares solvers require an overdetermined residual
  const Description inputNames(Description::BuildDefault(dim, "x"));
  LeastSquaresProblem problem(SymbolicFunction(inputNames, inputNames));
  if (bounds.getDimension())
    problem.setBounds(bounds);
  return problem;
}


CalibrationAlgoPage::CalibrationAlgoPage(QWidget* parent)
  : QWizardPage(parent)
{
}


void CalibrationAlgoPage::buildInterface()
{
  setTitle(tr("Optimization methods"));
  setSubTitle(tr("Choose the optimization algorithm used by the non linear calibration. Only the least-squares algorithms compatible with the parameter bounds are listed."));
  QVBoxLayout * pageLayout = new QVBoxLayout(this);

  QGroupBox * groupBox = new QGroupBox(tr("Available algorithms"));
  QGridLayout * groupBoxLayout = new QGridLayout(groupBox);

  algoTableView_ = new QTableView;
  RadioButtonDelegate * delegate = new RadioButtonDelegate(0, algoTableView_);
  LinkableItemDelegate * delegate2 = new LinkableItemDelegate(0, algoTableView_);
  algoTableView_->setItemDelegateForColumn(0, delegate);
  algoTableView_->setItemDelegateForColumn(1, delegate2);
  algoTableView_->setSelectionMode(QAbstractItemView::NoSelection);
  algoTableView_->verticalHeader()->hide();
  groupBoxLayout->addWidget(algoTableView_, 0, 0);
  groupBoxLayout->setRowStretch(0, 1);

  algoTableModel_ = new CustomStandardItemModel(0, 2, algoTableView_);
  algoTableView_->setModel(algoTableModel_);
  pageLayout->addWidget(groupBox);

  errorWidget_ = new ErrorWidget;
  pageLayout->addWidget(errorWidget_);
}


void CalibrationAlgoPage::initialize(const UnsignedInteger dim, const Interval & bounds, const OptimizationAlgorithm & currentAlgo)
{
  algoTableModel_->clear();
  algoTableModel_->setHorizontalHeaderItem(0, new QStandardItem(tr("Name")));
  algoTableModel_->setHorizontalHeaderItem(1, new QStandardItem(tr("Doc")));

  errorWidget_->reset();
  solverNames_.clear();
  if (dim)
  {
    // only least-squares solvers are offered for now
    const Description compatibleNames(CalibrationAnalysis::GetSolverNames(bounds, dim));
    const Bool withCeres(PlatformInfo::HasFeature("ceres"));
    const Bool withCMinpack(PlatformInfo::HasFeature("cminpack"));
    const Description ceresNames(withCeres ? Ceres::GetAlgorithmNames() : Description());
    for (UnsignedInteger i = 0; i < compatibleNames.getSize(); ++ i)
    {
      if ((withCeres && ceresNames.contains(compatibleNames[i]))
          || (withCMinpack && compatibleNames[i] == "CMinpack"))
        solverNames_.add(compatibleNames[i]);
    }
  }

  for (UnsignedInteger i = 0; i < solverNames_.getSize(); ++i)
  {
    algoTableModel_->setNotEditableItem(i, 0, solverNames_[i].c_str());
    algoTableModel_->setData(algoTableModel_->index(i, 0), (int)i, Qt::UserRole);
    const String docString = "<a href=\"" + OptimizationAnalysis::AlgorithmDictionary[solverNames_[i]].getDoc() + "\">doc</a>";
    algoTableModel_->setNotEditableItem(i, 1, QString::fromStdString(docString));
    algoTableModel_->setData(algoTableModel_->index(i, 1), (QString)OptimizationAnalysis::AlgorithmDictionary[solverNames_[i]].getDoc().c_str(), Qt::UserRole);
  }
  algoTableView_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  algoTableView_->horizontalHeader()->setStretchLastSection(true);

  // preselect the current solver if compatible, otherwise use the default
  // least-squares solver returned by OptimizationAlgorithm::Build
  UnsignedInteger index = 0;
  if (solverNames_.getSize())
  {
    const String currentClass(currentAlgo.getImplementation()->getClassName());
    Description::const_iterator it = solverNames_.end();
    for (Description::const_iterator it_i = solverNames_.begin(); it_i != solverNames_.end(); ++ it_i)
    {
      if (OptimizationAlgorithm::GetByName(*it_i).getImplementation()->getClassName() == currentClass)
      {
        it = it_i;
        break;
      }
    }
    if (it == solverNames_.end())
    {
      try
      {
        const String defaultClass(OptimizationAlgorithm::Build(BuildCalibrationProblem(dim, bounds)).getImplementation()->getClassName());
        for (Description::const_iterator it_i = solverNames_.begin(); it_i != solverNames_.end(); ++ it_i)
        {
          if (OptimizationAlgorithm::GetByName(*it_i).getImplementation()->getClassName() == defaultClass)
          {
            it = it_i;
            break;
          }
        }
        LOGWARN(OSS() << "Calibration problem has changed and the optimization algorithm is no longer available... Using " << solverNames_[it - solverNames_.begin()] << " as default.");
      }
      catch (const std::exception &)
      {
        it = solverNames_.begin();
      }
    }
    index = it - solverNames_.begin();
    algoTableView_->selectRow(index);
    algoTableModel_->setData(algoTableModel_->index(index, 0), true, Qt::CheckStateRole);
  }

  connect(algoTableView_, &QTableView::clicked, this, &CalibrationAlgoPage::updateRadioButtonsAlgoTable, Qt::UniqueConnection);
  connect(algoTableView_, &QTableView::clicked, this, &CalibrationAlgoPage::openDoc, Qt::UniqueConnection);
}


String CalibrationAlgoPage::getSolverName() const
{
  if (!(algoTableModel_ && algoTableView_))
    throw InternalException(HERE) << "Error in CalibrationAlgoPage::getSolverName";

  QModelIndex selectedAlgoIndex;
  for (int i = 0; i < algoTableModel_->rowCount(); ++i)
    if (algoTableModel_->data(algoTableModel_->index(i, 0), Qt::CheckStateRole).toBool())
      selectedAlgoIndex = algoTableModel_->index(i, 0);

  if (selectedAlgoIndex.isValid())
    return solverNames_[algoTableModel_->data(selectedAlgoIndex, Qt::UserRole).toInt()];
  else if (solverNames_.getSize())
    return solverNames_[0];
  throw InternalException(HERE) << "Error in CalibrationAlgoPage::getSolverName: no compatible algorithm";
}


bool CalibrationAlgoPage::validatePage()
{
  if (!solverNames_.getSize())
  {
    errorWidget_->setFramelessErrorMessage(tr("Cannot find a compatible algorithm"));
    return false;
  }
  if (!errorWidget_->toPlainText().isEmpty())
    return false;
  return QWizardPage::validatePage();
}


void CalibrationAlgoPage::updateRadioButtonsAlgoTable(QModelIndex current)
{
  if (!algoTableModel_ || current.row() < 0 || current.column() > 0)
    return;

  for (int i = 0; i < algoTableModel_->rowCount(); ++i)
  {
    if (algoTableModel_->index(i, 0).row() == current.row())
      algoTableModel_->setData(algoTableModel_->index(i, 0), true, Qt::CheckStateRole);
    else
      algoTableModel_->setData(algoTableModel_->index(i, 0), false, Qt::CheckStateRole);
  }
}


void CalibrationAlgoPage::openDoc(QModelIndex current)
{
  if (!algoTableModel_ || current.row() < 0 || current.column() != 1)
    return;

  QString urlLink = algoTableModel_->data(algoTableModel_->index(current.row(), 1), Qt::UserRole).toString();
  FileTools::OpenUrl(urlLink);
}

// -----------------------------------------------------

CalibrationAnalysisWizard::CalibrationAnalysisWizard(const Analysis &analysis, const bool isGeneralWizard, QWidget *parent)
  : AnalysisWizard(analysis, parent)
{
  const auto * calibrationAnalysis = dynamic_cast<CalibrationAnalysis*>(analysis_.getImplementation().get());
  if (!calibrationAnalysis)
    throw InvalidArgumentException(HERE) << "The analysis is not a CalibrationAnalysis";
  const DesignOfExperiment observations(calibrationAnalysis->getObservations());

  if (isGeneralWizard)
  {
    if (Observer * obs = observations.getImplementation().get()->getObserver("Study"))
    {
      const StudyImplementation * study = dynamic_cast<StudyImplementation*>(obs);
      Q_ASSERT(study);
      for (UnsignedInteger i = 0; i < study->getDataModels().getSize(); ++i)
      {
        if (study->getDataModels()[i].hasPhysicalModel())
        {
          const DesignOfExperiment observations_i(study->getDataModels()[i]);
          if (observations_i.getPhysicalModel() == observations.getPhysicalModel())
            observationsList_.append(observations_i);
        }
      }
    }
  }
  else
  {
    observationsList_.append(observations);
  }
  // store default size for when pages get resized;
  defaultSize_ = size();
  buildInterface();

  connect(this, &CalibrationAnalysisWizard::currentIdChanged, this, &CalibrationAnalysisWizard::fitContent);
}


void CalibrationAnalysisWizard::buildInterface()
{
  setWindowTitle(tr("Calibration"));
  docLink_ = "user_manual/graphical_interface/deterministic_analysis/user_manual_deterministic_analysis.html#calibrationwizard";

  // First Page: choose the observations and the method of calibration analysis
  introPage_ = new CalibrationIntroPage(this);
  introPage_->initialize(analysis_, observationsList_);
  setPage(Page_Intro, introPage_);
  connect(introPage_, &CalibrationIntroPage::observationsChanged, this, &CalibrationAnalysisWizard::updatePages);

  // Second Page: choose the calibrated variables
  refPointPage_ = new CalibrationReferencePointPage(this);
  setPage(Page_RefPoint, refPointPage_);

  // third page : prior distribution
  priorDistPage_ = new CalibrationDistributionPage(tr("Gaussian prior distribution"),
      tr("Define the covariance matrix of the parameters θ to calibrate."),
      this);

  connect(refPointPage_, &CalibrationReferencePointPage::modelChanged, priorDistPage_, &CalibrationDistributionPage::updateData);
  setPage(Page_PriorDist, priorDistPage_);


  // fourth page : observations error distribution
  obsErrorDistPage_ = new CalibrationDistributionPage(tr("Gaussian distribution of the output observations error"),
      tr("Define the covariance matrix of the output observations error."),
      this);
  setPage(Page_ObsErrorDist, obsErrorDistPage_);

  // bounds page
  boundsPage_ = new CalibrationBoundsPage(this);
  setPage(Page_Bounds, boundsPage_);

  // algo page : only used by the non linear methods
  algoPage_ = new CalibrationAlgoPage(this);
  algoPage_->buildInterface();
  setPage(Page_Algo, algoPage_);

  connect(refPointPage_, &CalibrationReferencePointPage::modelChanged, this, &CalibrationAnalysisWizard::updateBoundsPage);
  connect(boundsPage_, &CalibrationBoundsPage::boundsChanged, this, &CalibrationAnalysisWizard::updateAlgoPage);

  initializePages();

  // parameters page
  paramPage_ = new CalibrationParametersPage(this);
  paramPage_->initialize(analysis_);
  setPage(Page_Param, paramPage_);

  setStartId(Page_Intro);
}


void CalibrationAnalysisWizard::initializePages()
{
  const CalibrationAnalysis * analysis_ptr = dynamic_cast<const CalibrationAnalysis*>(analysis_.getImplementation().get());

  // - define Normal distribution
  InputCollection inputs;
  const Description observedInputs(analysis_ptr->getObservations().getInputSample().getDescription());
  const Description calibratedInputs(analysis_ptr->getPriorDistribution().getDescription());
  const Description fixedInputs(analysis_ptr->getFixedInputs().getDescription());
  for (UnsignedInteger i = 0; i < analysis_ptr->getPhysicalModel().getInputDimension(); ++i)
  {
    Input input(analysis_ptr->getPhysicalModel().getInputs()[i]);
    const String inputName(input.getName());

    // input to calibrate
    Description::const_iterator it = std::find(calibratedInputs.begin(), calibratedInputs.end(), inputName);
    if (it != calibratedInputs.end())
    {
      const UnsignedInteger j = it - calibratedInputs.begin();
      const Distribution dist_ind(analysis_ptr->getPriorDistribution().getMarginal(j));
      const Scalar value = dist_ind.getMean()[0];
      if (dist_ind.getImplementation()->getClassName() == "Normal")
        input.setDistribution(dist_ind);
      else
        input.setDistribution(DistributionDictionary::BuildDistribution("Normal", value));
      input.setValue(value);
      inputs.add(input);
      continue;
    }
    // fixed input
    it = std::find(fixedInputs.begin(), fixedInputs.end(), inputName);
    if (it != fixedInputs.end())
    {
      const UnsignedInteger j = it - fixedInputs.begin();
      const Scalar value = analysis_ptr->getFixedInputs()[j];
      const Distribution normal(DistributionDictionary::BuildDistribution("Normal", value));
      input.setDistribution(normal);
      input.setValue(value);
      input.setStochastic(false);
      inputs.add(input);
      continue;
    }
    // if observed input : do nothing
    // else : input is calibrated
    it = std::find(observedInputs.begin(), observedInputs.end(), inputName);
    if (it == observedInputs.end())
    {
      input.setDistribution(DistributionDictionary::BuildDistribution("Normal", input.getValue()));
      inputs.add(input);
    }
  }

  // fake model
  SymbolicPhysicalModel model;
  model.setInputs(inputs);
  if (!analysis_ptr->getPriorDistribution().hasIndependentCopula())
  {
    // build a NormalCopula
    // cannot take only priorDistribution.getCopula() because pm.setCopula
    // does not manage MarginalDistribution and BlockIndependentCopula
    // We get first the indices of the correlated inputs
    CorrelationMatrix m(analysis_ptr->getPriorDistribution().getSpearmanCorrelation());
    QSet<int> ind;
    for (UnsignedInteger i = 0; i < m.getDimension(); ++i)
    {
      for (UnsignedInteger j = i + 1; j < m.getDimension(); ++j)
      {
        if (m(i, j) != 0)
        {
          ind << i;
          ind << j;
        }
      }
    }
    QList<int> indices(ind.values());
    CorrelationMatrix m2(ind.size());
    Description correlatedInputs(ind.size());
    for (UnsignedInteger i = 0; i < m2.getDimension(); ++i)
    {
      correlatedInputs[i] = calibratedInputs[indices[i]];
      for (UnsignedInteger j = i + 1; j < m2.getDimension(); ++j)
        m2(i, j) = m(indices[i], indices[j]);
    }
    model.addCopula(correlatedInputs, NormalCopula(NormalCopula::GetCorrelationFromSpearmanCorrelation(m2)));
  }

  // update the table of the reference point page and the prior distribution page
  refPointPage_->updateData(model);
  priorDistPage_->updateData(model);

  // define a fake model to build a probabilistic model window
  const Description observedOutput(analysis_ptr->getObservations().getOutputSample().getDescription());
  SymbolicPhysicalModel outputModel;
  for (UnsignedInteger i = 0; i < observedOutput.getSize(); ++i)
    outputModel.addInput(Input(observedOutput[i], Normal(0, std::sqrt(analysis_ptr->getErrorCovariance()(i, i)))));
  obsErrorDistPage_->updateData(outputModel);

  updateBoundsPage();
  updateAlgoPage();
}


bool CalibrationAnalysisWizard::isNonLinear() const
{
  return field("nonLinearGaussianButton").toBool() || field("nonLinearLeastSquaresButton").toBool();
}


void CalibrationAnalysisWizard::updateBoundsPage()
{
  const CalibrationAnalysis * analysis_ptr = dynamic_cast<const CalibrationAnalysis*>(analysis_.getImplementation().get());
  const PointWithDescription calibratedInputs(refPointPage_->getCalibratedInputs());
  Interval bounds;
  // keep the current bounds when they still match the calibrated inputs
  const Interval currentBounds(boundsPage_->getBounds());
  if (currentBounds.getDimension() == calibratedInputs.getSize())
    bounds = currentBounds;
  else
  {
    const Interval analysisBounds(analysis_ptr->getBounds());
    if (analysisBounds.getDimension() == calibratedInputs.getSize())
      bounds = analysisBounds;
  }
  boundsPage_->updateData(calibratedInputs, bounds);
}


void CalibrationAnalysisWizard::updateAlgoPage()
{
  const CalibrationAnalysis * analysis_ptr = dynamic_cast<const CalibrationAnalysis*>(analysis_.getImplementation().get());
  const UnsignedInteger dim = refPointPage_->getCalibratedInputs().getSize();
  Interval bounds;
  if (dim)
  {
    const Interval pageBounds(boundsPage_->getBounds());
    if (pageBounds.getDimension() == dim)
      bounds = pageBounds;
  }
  // preserve the session selection when possible, else use the analysis algorithm
  OptimizationAlgorithm currentAlgo(analysis_ptr->getOptimizationAlgorithm());
  try
  {
    currentAlgo = OptimizationAlgorithm::GetByName(algoPage_->getSolverName());
  }
  catch (const std::exception &)
  {
  }
  algoPage_->initialize(dim, bounds, currentAlgo);
}


// slot : keep argument because DOE can be changed (on IntroPage)
void CalibrationAnalysisWizard::updatePages(const DesignOfExperiment &DOE)
{
  // fake objects to reuse existing wizard pages
  const CalibrationAnalysis * analysis_ptr = dynamic_cast<const CalibrationAnalysis*>(analysis_.getImplementation().get());

  const Description observedVariables(DOE.getInputSample().getDescription());
  // - define Normal distribution
  InputCollection inputs;
  for (UnsignedInteger i = 0; i < analysis_ptr->getPhysicalModel().getInputDimension(); ++i)
  {
    Input input(analysis_ptr->getPhysicalModel().getInputs()[i]);
    if (!observedVariables.contains(input.getName()))
    {
      // by default, input to calibrate
      const Distribution normal(DistributionDictionary::BuildDistribution("Normal", input.getValue()));
      input.setDistribution(normal);
      inputs.add(input);
    }
  }
  SymbolicPhysicalModel model;
  model.setInputs(inputs);

  // update the table of the reference point page and the prior distribution page
  refPointPage_->updateData(model);
  priorDistPage_->updateData(model);

  // define a fake model to build a probabilistic model window
  // query the analysis for the default observation error (from the observations range)
  const Sample outputSample(DOE.getOutputSample());
  const Description observedOutput(outputSample.getDescription());
  const CovarianceMatrix defaultCovariance(CalibrationAnalysis::BuildDefaultErrorCovariance(outputSample));
  SymbolicPhysicalModel outputModel;
  for (UnsignedInteger i = 0; i < observedOutput.getSize(); ++i)
  {
    const Scalar sigma = std::sqrt(defaultCovariance(i, i));
    outputModel.addInput(Input(observedOutput[i], Normal(0, sigma)));
  }
  obsErrorDistPage_->updateData(outputModel);

  updateBoundsPage();
}


int CalibrationAnalysisWizard::nextId() const
{
  switch (currentId())
  {
    case Page_Intro:
      return Page_RefPoint;
    case Page_RefPoint:
      if (field("nonLinearGaussianButton").toBool() || field("linearGaussianButton").toBool())
        return Page_PriorDist;
      else
        return Page_Bounds;
    case Page_PriorDist:
      return Page_ObsErrorDist;
    case Page_ObsErrorDist:
      return Page_Bounds;
    case Page_Bounds:
      if (isNonLinear())
        return Page_Algo;
      else
        return Page_Param;
    case Page_Algo:
      return Page_Param;
    default:
      return -1;
  }
}


Analysis CalibrationAnalysisWizard::getAnalysis() const
{
  CalibrationAnalysis calibration(analysis_.getName(), introPage_->getObservations());
  calibration.setMethodName(calibration.GetMethodNames()[introPage_->getMethodId()]);
  // if gaussian algorithm
  if (field("nonLinearGaussianButton").toBool() || field("linearGaussianButton").toBool())
  {
    calibration.setCalibratedInputs(priorDistPage_->getDistribution().getDescription(),
                                    priorDistPage_->getDistribution(),
                                    refPointPage_->getFixedValues().getDescription(),
                                    refPointPage_->getFixedValues()
                                   );
    calibration.setErrorCovariance(obsErrorDistPage_->getDistribution().getCovariance());
  }
  // if least squares algorithm
  else
  {
    JointDistribution distribution(JointDistribution::DistributionCollection(refPointPage_->getCalibratedInputs().getSize(), Dirac()));
    distribution.setParameter(refPointPage_->getCalibratedInputs());
    calibration.setCalibratedInputs(refPointPage_->getCalibratedInputs().getDescription(),
                                    distribution,
                                    refPointPage_->getFixedValues().getDescription(),
                                    refPointPage_->getFixedValues()
                                   );
  }
  if (isNonLinear())
  {
    const UnsignedInteger nbCalibrated = calibration.getCalibratedInputs().getSize();
    if (nbCalibrated)
    {
      calibration.setOptimizationAlgorithm(OptimizationAlgorithm::GetByName(algoPage_->getSolverName()));
    }
  }
  {
    const UnsignedInteger nbCalibrated = calibration.getCalibratedInputs().getSize();
    if (nbCalibrated)
    {
      const Interval bounds(boundsPage_->getBounds());
      // an interval without any finite bound is equivalent to no bounds
      bool hasFiniteBounds = bounds.getDimension() == nbCalibrated;
      if (hasFiniteBounds)
      {
        hasFiniteBounds = false;
        for (UnsignedInteger i = 0; i < bounds.getDimension(); ++ i)
        {
          if (bounds.getFiniteLowerBound()[i] || bounds.getFiniteUpperBound()[i])
          {
            hasFiniteBounds = true;
            break;
          }
        }
      }
      if (hasFiniteBounds)
        calibration.setBounds(bounds);
    }
  }
  paramPage_->updateAnalysis(&calibration);

  return calibration;
}

void CalibrationAnalysisWizard::fitContent(int /*id*/)
{
  // adjust size for pages w. MarginalsWidget (the algo table has its own scrollbars), reset size for others
  switch (currentId())
  {
  case Page_PriorDist:
  case Page_ObsErrorDist:
    adjustSize();
    return;
  default:
    resize(defaultSize_);
    return;
  }
}



}
