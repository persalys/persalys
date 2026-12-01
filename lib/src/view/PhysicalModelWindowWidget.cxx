//                                               -*- C++ -*-
/**
 *  @brief QWidget to visualize the variables of the physical model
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
#include "persalys/PhysicalModelWindowWidget.hxx"

#include "persalys/ModelEvaluation.hxx"
#include "persalys/LineEditWithQValidatorDelegate.hxx"
#include "persalys/CheckableHeaderView.hxx"
#include "persalys/SpinBoxDelegate.hxx"
#include "persalys/DifferentiationTableModel.hxx"
#include "persalys/GradientTableModel.hxx"
#include "persalys/FieldModelEvaluation.hxx"
#include "persalys/FieldModelEvaluationResultWindow.hxx"

#include <QHeaderView>
#include <QSplitter>
#include <QScrollBar>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QScrollArea>
#include <QSpinBox>
#include <QSettings>
#include <QApplication>

using namespace OT;

namespace PERSALYS
{

PhysicalModelWindowWidget::PhysicalModelWindowWidget(const PhysicalModelItem * item)
  : QTabWidget()
  , physicalModel_(item->getPhysicalModel())
{
  connect(item, &PhysicalModelItem::numberInputsChanged, this, &PhysicalModelWindowWidget::updateInputTableData);
  connect(item, &PhysicalModelItem::inputListDefinitionChanged, this, &PhysicalModelWindowWidget::updateInputTableData);

  connect(item, &PhysicalModelItem::numberOutputsChanged, this, &PhysicalModelWindowWidget::updateOutputTableData);
  connect(item, &PhysicalModelItem::outputChanged, this, &PhysicalModelWindowWidget::updateOutputTableData);

  if (!physicalModel_.hasMesh())
    connect(item, &PhysicalModelItem::inputListDifferentiationChanged, this, &PhysicalModelWindowWidget::updateDifferentiationTableData);

  connect(item, &PhysicalModelItem::meshChanged, this, &PhysicalModelWindowWidget::updateIndexParamLabel);

  buildInterface();
}


void PhysicalModelWindowWidget::buildInterface()
{
  addDefinitionTab();
  if (!physicalModel_.hasMesh())
    addDifferentiationTab();
}

void PhysicalModelWindowWidget::addDefinitionTab()
{
  QScrollArea * scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);

  QWidget * tab = new QWidget;
  QVBoxLayout * vbox = new QVBoxLayout(tab);
  scrollArea->setWidget(tab);

  QSplitter * verticalSplitter = new QSplitter(Qt::Vertical);

  // Table Inputs -------------------------------------------
  QGroupBox * inputsBox = new QGroupBox(tr("Inputs"));
  QVBoxLayout * inputsLayout = new QVBoxLayout(inputsBox);

  inputTableView_ = new CopyableTableView;
  inputTableView_->setEditTriggers(QTableView::AllEditTriggers);
  inputTableView_->setItemDelegateForColumn(0, new LineEditWithQValidatorDelegate(inputTableView_));
  inputTableView_->horizontalHeader()->setStretchLastSection(true);

  inputTableModel_ = new InputTableModel(physicalModel_, inputTableView_);
  inputTableView_->setModel(inputTableModel_);

  // connections
  connect(this, &PhysicalModelWindowWidget::updateInputTableData, inputTableModel_, &InputTableModel::updateData);

  inputsLayout->addWidget(inputTableView_);

  // buttons Add/Remove input
  if (physicalModel_.getImplementation()->getClassName().find("Symbolic") != std::string::npos)
  {
    QPushButton * addInputLineButton = new QPushButton(QIcon(":/images/list-add.png"), tr("Add"));
    addInputLineButton->setToolTip(tr("Add an input"));
    connect(addInputLineButton, &QPushButton::clicked, inputTableModel_, &InputTableModel::addLine);

    QPushButton * removeInputLineButton = new QPushButton(QIcon(":/images/list-remove.png"), tr("Remove"));
    removeInputLineButton->setToolTip(tr("Remove the selected input"));
    connect(removeInputLineButton, &QPushButton::clicked, this, QOverload<>::of(&PhysicalModelWindowWidget::removeInputLine));
    connect(this, QOverload<QModelIndex>::of(&PhysicalModelWindowWidget::removeInputLine), inputTableModel_, &InputTableModel::removeLine);

    QHBoxLayout * buttonsLayout = new QHBoxLayout;
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(addInputLineButton);
    buttonsLayout->addWidget(removeInputLineButton);
    inputsLayout->addLayout(buttonsLayout);
  }

  // index parameter label
  if (physicalModel_.hasMesh())
  {
    indexParamLabel_ = new QLabel;
    inputsLayout->addWidget(indexParamLabel_);
    updateIndexParamLabel();
  }

  verticalSplitter->addWidget(inputsBox);
  verticalSplitter->setStretchFactor(0, 5);

  // Table Outputs -------------------------------------------
  QGroupBox * outputsBox = new QGroupBox(tr("Outputs"));
  QVBoxLayout * outputsLayout = new QVBoxLayout(outputsBox);

  // table view
  outputTableView_ = new CopyableTableView;
  outputTableView_->setEditTriggers(QTableView::AllEditTriggers);
  outputTableView_->setItemDelegateForColumn(0, new LineEditWithQValidatorDelegate(true, outputTableView_));

  outputTableModel_ = new OutputTableModel(physicalModel_, outputTableView_);
  outputTableView_->setModel(outputTableModel_);

  // table header view
  CheckableHeaderView * outputTableHeaderView = new CheckableHeaderView;
  outputTableHeaderView->setStretchLastSection(true);
  outputTableView_->setHorizontalHeader(outputTableHeaderView);

  // connections
  connect(this, &PhysicalModelWindowWidget::updateOutputTableData, outputTableModel_, &OutputTableModel::updateData);

  outputsLayout->addWidget(outputTableView_);

  // buttons
  QHBoxLayout * outputButtonsLayout = new QHBoxLayout;

  QLabel * timeInfo = new QLabel();
  outputButtonsLayout->addWidget(timeInfo);
  outputsLayout->addLayout(outputButtonsLayout);
  outputButtonsLayout->addStretch();
  connect(this, &PhysicalModelWindowWidget::evaluateOutputsRequested, [this, timeInfo] ()
  {
    timeInfo->clear();
    evaluateOutputs();
    setCurrentIndex(0);
    if(physicalModel_.getEvalTime() > 0)
      timeInfo->setText(tr("Elapsed time") + ": " + QtOT::FormatDuration(physicalModel_.getEvalTime()));
  });

  // buttons Add/Remove output
  if (physicalModel_.getImplementation()->getClassName().find("Symbolic") != std::string::npos)
  {
    QPushButton * addOutputLineButton = new QPushButton(QIcon(":/images/list-add.png"), tr("Add"));
    addOutputLineButton->setToolTip(tr("Add an output"));
    connect(addOutputLineButton, &QPushButton::clicked, outputTableModel_, &OutputTableModel::addLine);

    QPushButton * removeOutputLineButton = new QPushButton(QIcon(":/images/list-remove.png"), tr("Remove"));
    removeOutputLineButton->setToolTip(tr("Remove the selected output"));
    connect(removeOutputLineButton, &QPushButton::clicked, this, QOverload<>::of(&PhysicalModelWindowWidget::removeOutputLine));
    connect(this, QOverload<QModelIndex>::of(&PhysicalModelWindowWidget::removeOutputLine), outputTableModel_, &OutputTableModel::removeLine);

    outputButtonsLayout->addWidget(addOutputLineButton);
    outputButtonsLayout->addWidget(removeOutputLineButton);
  }

  verticalSplitter->addWidget(outputsBox);
  verticalSplitter->setStretchFactor(1, 3);

  vbox->addWidget(verticalSplitter);

  // - error message label
  connect(inputTableModel_, &InputTableModel::errorMessageChanged, this, &PhysicalModelWindowWidget::errorMessageChanged);
  connect(outputTableModel_, &OutputTableModel::errorMessageChanged, this, &PhysicalModelWindowWidget::errorMessageChanged);


  addTab(scrollArea, tr("Definition"));
}

void PhysicalModelWindowWidget::addDifferentiationTab()
{
  auto * tab = new QWidget;
  auto * vbox = new QVBoxLayout(tab);

  if (physicalModel_.getImplementation()->getClassName() != "MetaModel")
  {
    auto * label = new QLabel(tr("Finite difference step definition"));
    label->setStyleSheet("QLabel {font: bold;}");
    vbox->addWidget(label);

    auto * differentiationTableView = new CopyableTableView;
    differentiationTableView->horizontalHeader()->setStretchLastSection(true);

    auto * spinBoxDelegate = new SpinBoxDelegate(differentiationTableView);
    spinBoxDelegate->setSpinBoxType(SpinBoxDelegate::differentiationStep);
    differentiationTableView->setItemDelegateForColumn(1, spinBoxDelegate);
    differentiationTableView->setEditTriggers(QTableView::AllEditTriggers);

    auto * differentiationTableModel  = new DifferentiationTableModel(physicalModel_, differentiationTableView);
    differentiationTableView->setModel(differentiationTableModel);

    // connections
    connect(spinBoxDelegate, &SpinBoxDelegate::applyToAllRequested, differentiationTableModel, &DifferentiationTableModel::applyValueToAll);
    connect(this, &PhysicalModelWindowWidget::updateInputTableData, differentiationTableModel, &DifferentiationTableModel::updateData);
    connect(this, &PhysicalModelWindowWidget::updateDifferentiationTableData, differentiationTableModel, &DifferentiationTableModel::updateData);
    connect(inputTableModel_, &InputTableModel::inputNumberChanged, differentiationTableModel, &DifferentiationTableModel::updateData);
    connect(inputTableModel_, &InputTableModel::inputNameChanged, differentiationTableModel, &DifferentiationTableModel::updateData);

    vbox->addWidget(differentiationTableView);
  }

  auto * label = new QLabel(tr("Gradient values"));
  vbox->addWidget(label);

  auto * gradientTableView = new CopyableTableView;
  gradientTableView->horizontalHeader()->setStretchLastSection(true);

  auto * gradientTableModel  = new GradientTableModel(physicalModel_, gradientTableView);
  gradientTableView->setModel(gradientTableModel);

  // connections
  connect(this, &PhysicalModelWindowWidget::updateInputTableData, gradientTableModel, &GradientTableModel::updateData);
  connect(this, &PhysicalModelWindowWidget::updateOutputTableData, gradientTableModel, &GradientTableModel::updateData);

  connect(inputTableModel_, &InputTableModel::inputNumberChanged, gradientTableModel, &GradientTableModel::updateData);
  connect(inputTableModel_, &InputTableModel::inputNameChanged, gradientTableModel, &GradientTableModel::updateData);

  connect(outputTableModel_, &OutputTableModel::dataChanged, gradientTableModel, &GradientTableModel::updateData);
  connect(gradientTableModel, &GradientTableModel::errorMessageChanged, this, &PhysicalModelWindowWidget::errorMessageChanged);

  connect(this, &PhysicalModelWindowWidget::evaluateGradientRequested, [ = ] ()
  {
    gradientTableModel->evaluateGradient();
    setCurrentIndex(1);
  });

  vbox->addWidget(gradientTableView);

  addTab(tab, tr("Differentiation"));
}

void PhysicalModelWindowWidget::resizeEvent(QResizeEvent* event)
{
  QTabWidget::resizeEvent(event);

  if (event->oldSize().width() > 0)
  {
    resizeInputTable();
    resizeOutputTable();
  }
}


void PhysicalModelWindowWidget::paintEvent(QPaintEvent * event)
{
  QTabWidget::paintEvent(event);

  // initialize tables size
  if (isFirstPaint_)
  {
    resizeInputTable();
    resizeOutputTable();
    isFirstPaint_ = false;
  }
}


void PhysicalModelWindowWidget::resizeInputTable()
{
  const int width = inputTableView_->horizontalHeader()->width();
  const int minSectionSize = outputTableView_->horizontalHeader()->minimumSectionSize();
  inputTableView_->horizontalHeader()->resizeSection(0, minSectionSize);
  inputTableView_->horizontalHeader()->resizeSection(1, width - 2.4 * minSectionSize);
  inputTableView_->horizontalHeader()->resizeSection(2, minSectionSize);
}


void PhysicalModelWindowWidget::resizeOutputTable()
{
  const int width = outputTableView_->horizontalHeader()->width();

  const int minSectionSize = outputTableView_->horizontalHeader()->minimumSectionSize();
  outputTableView_->horizontalHeader()->resizeSection(0, minSectionSize);

  if (physicalModel_.getImplementation()->getClassName().find("Symbolic") == std::string::npos)
  {
    outputTableView_->setColumnHidden(2, true); // hide formula section
    outputTableView_->horizontalHeader()->resizeSection(1, width - 2 * minSectionSize);
    if (!physicalModel_.hasMesh())
      outputTableView_->horizontalHeader()->resizeSection(3, minSectionSize);
  }
  else
  {
    const int width2 = width - 2 * minSectionSize;
    outputTableView_->horizontalHeader()->resizeSection(1, width2 * 4 / 10);
    outputTableView_->horizontalHeader()->resizeSection(2, width2 * 5 / 10);
  }
}


void PhysicalModelWindowWidget::removeInputLine()
{
  if (inputTableView_->selectionModel()->hasSelection())
  {
    QModelIndex index = inputTableView_->selectionModel()->currentIndex();
    emit removeInputLine(index);
    const int lastRow = inputTableView_->model()->rowCount() - 1;

    if (lastRow + 1)
      inputTableView_->selectRow(lastRow);
  }
}


void PhysicalModelWindowWidget::removeOutputLine()
{
  if (outputTableView_->selectionModel()->hasSelection())
    emit removeOutputLine(outputTableView_->selectionModel()->currentIndex());
}


void PhysicalModelWindowWidget::evaluateOutputs()
{
  // if no outputs do nothing
  if (!physicalModel_.getSelectedOutputsNames().getSize())
    return;

  QApplication::setOverrideCursor(Qt::WaitCursor);

  // evaluate
  if (!physicalModel_.hasMesh())
  {
    ModelEvaluation eval("anEval", physicalModel_);
    try
    {
      eval.run();
    }
    catch (const std::exception &)
    {
      // do nothing
    }

    // get result
    Sample outputSample(eval.getResult().getDesignOfExperiment().getOutputSample());

    // check
    if (!eval.getErrorMessage().empty())
    {
      emit errorMessageChanged(QString(eval.getErrorMessage().c_str()));
      physicalModel_.setEvalTime(0);
      QApplication::restoreOverrideCursor();
      return;
    }
    if (!outputSample.getSize())
    {
      emit errorMessageChanged(tr("Not possible to evaluate the outputs"));
      physicalModel_.setEvalTime(0);
      QApplication::restoreOverrideCursor();
      return;
    }

    // set output value
    for (UnsignedInteger i = 0; i < outputSample.getDimension(); ++ i)
      physicalModel_.setOutputValue(outputSample.getDescription()[i], outputSample(0, i));
    physicalModel_.setEvalTime(eval.getElapsedTime());
  }
  else
  {
    if (count() > 1)
      removeTab(1);
    FieldModelEvaluation eval("anEval", physicalModel_);
    try
    {
      eval.run();

      Sample inputSample(eval.getOriginalInputSample());
      inputSample.setDescription(physicalModel_.getInputNames());
      FieldModelEvaluationResultWidget * widget = new FieldModelEvaluationResultWidget(inputSample, eval.getProcessSample(), this);
      addTab(widget, tr("Evaluation"));
      setCurrentIndex(2);
    }
    catch (const std::exception& ex)
    {
      emit errorMessageChanged(tr("Not possible to evaluate the outputs %1").arg(ex.what()));
      physicalModel_.setEvalTime(0);
      QApplication::restoreOverrideCursor();
      return;
    }
    physicalModel_.setEvalTime(eval.getElapsedTime());
  }
  QApplication::restoreOverrideCursor();
  emit resetMessageLabel();
}

void PhysicalModelWindowWidget::updateIndexParamLabel()
{
  indexParamLabel_->setText(tr("Index parameter : %1").arg(physicalModel_.getMeshModel().getIndexParameters()[0].getName().c_str()));
}

}
