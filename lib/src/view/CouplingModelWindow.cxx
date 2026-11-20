//                                               -*- C++ -*-
/**
 *  @brief QMdiSubWindow to define a coupling physical model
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
#include "persalys/CouplingModelWindow.hxx"

#include "persalys/DifferentiationTableModel.hxx"
#include "persalys/GradientTableModel.hxx"
#include "persalys/EnvironmentTableModel.hxx"
#include "persalys/CopyableTableView.hxx"
#include "persalys/SpinBoxDelegate.hxx"
#include "persalys/DoubleSpinBox.hxx"
#include "persalys/CollapsibleGroupBox.hxx"
#include "persalys/StudyTreeViewModel.hxx"
#include "persalys/EditButtonDelegate.hxx"
#include "persalys/ModelEvaluation.hxx"
#include "persalys/InputTableModel.hxx"
#include "persalys/OutputTableModel.hxx"
#include "persalys/CodeDelegate.hxx"
#include "persalys/LineEditWithQValidatorDelegate.hxx"
#include "persalys/AnsysWizard.hxx"
#include "persalys/QtTools.hxx"
#include "persalys/CheckModelButtonGroup.hxx"

#include <QApplication>
#include <QGroupBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QTableView>
#include <QHeaderView>
#include <QScrollArea>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QTextStream>
#include <QSplitter>
#include <QSettings>
#include <QPointer>

using namespace OT;

namespace PERSALYS
{
CouplingModelWindow::CouplingModelWindow(PhysicalModelItem *item, QWidget *parent)
  : SubWindow(item, parent)
{
  model_ = dynamic_cast<CouplingPhysicalModel*>(item->getPhysicalModel().getImplementation().get());

  connect(item, &PhysicalModelItem::codeChanged, [ = ]()
  {
    updateStepTabWidget(item);
  });

  auto * mainLayout = new QVBoxLayout(this);
  QString docLink("user_manual/graphical_interface/physical_model/user_manual_physical_model.html#coupling-model-define-a-physical-model-to-wrap-an-external-code-using-file-exchange");

  mainLayout->addWidget(new TitleLabel(tr("Coupling model"), docLink));

  QTabWidget * mainTabWidget = new QTabWidget;
  mainLayout->addWidget(mainTabWidget, 1);

  QWidget * tab = new QWidget;
  QGridLayout * tabLayout = new QGridLayout(tab);
  mainTabWidget->addTab(tab, tr("Definition"));

  auto * sshLayout = new QHBoxLayout;
  tabLayout->addLayout(sshLayout, 0, 0, 1, 2);

  auto * runViaSshCheckBox = new QCheckBox(tr("Run via ssh"));
  sshLayout->addWidget(runViaSshCheckBox);

  auto * hostnameLabel = new QLabel(tr("Hostname"));
  auto * hostnameLineEdit = new QLineEdit(QString::fromStdString(model_->getSSHHostname()));
  hostnameLineEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("([^\r\n]*)"), hostnameLineEdit));
  sshLayout->addWidget(hostnameLabel);
  sshLayout->addWidget(hostnameLineEdit, 20);

  sshLayout->addStretch(1);
  
  auto * sshWarningWidget = new ErrorWidget;
  sshWarningWidget->setWordWrap(true);
  sshWarningWidget->usePadding(false);
  sshWarningWidget->setMessage(
    tr("All absolute file paths in the command must point to paths on the remote server, not on the local host."),
    ErrorWidget::Warning
  );
  sshLayout->addWidget(sshWarningWidget, 20);
  sshLayout->addStretch(2);

  const bool runViaSsh = !model_->getSSHHostname().empty();
  runViaSshCheckBox->setChecked(runViaSsh);
  sshWarningWidget->setVisible(runViaSsh);
  hostnameLabel->setVisible(runViaSsh);
  hostnameLineEdit->setVisible(runViaSsh);

  connect(runViaSshCheckBox, &QCheckBox::toggled, [this, sshWarningWidget, hostnameLabel, hostnameLineEdit](bool toggled)
  {
    sshWarningWidget->setVisible(toggled);
    hostnameLabel->setVisible(toggled);
    hostnameLineEdit->setVisible(toggled);
    model_->blockNotification("PhysicalModelDefinitionItem");
    if (!toggled)
      model_->setSSHHostname("");
    else
      model_->setSSHHostname(hostnameLineEdit->text().toUtf8().constData());
    model_->blockNotification();
  });

  connect(hostnameLineEdit, &QLineEdit::editingFinished, [this, runViaSshCheckBox, hostnameLineEdit]()
  {
    if (!runViaSshCheckBox->isChecked())
      return;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSSHHostname(hostnameLineEdit->text().toUtf8().constData());
    model_->blockNotification();
  });

  stepTabWidget_ = new DynamicTabWidget;
  tabLayout->addWidget(stepTabWidget_, 1, 0, 1, 2);
  connect(stepTabWidget_, &DynamicTabWidget::newTabRequested, [ = ]()
  {
    CouplingStepCollection csColl(model_->getSteps());
    csColl.add(CouplingStep());
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    CouplingStepWidget * csWidget = new CouplingStepWidget(item, model_, csColl.getSize() - 1);
    stepTabWidget_->addTab(csWidget, tr("Step") + " " + QString::number(stepTabWidget_->count()));
    connect(csWidget, &CouplingStepWidget::updateStepRequested, [ = ]()
    {
      updateStepTabWidget(item);
    });
    connect(csWidget, &CouplingStepWidget::variableListChanged, this, &CouplingModelWindow::variableListChanged);
  });
  connect(stepTabWidget_, &DynamicTabWidget::removeTabRequested, [ = ](int index)
  {
    CouplingStepCollection csColl(model_->getSteps());
    csColl.erase(csColl.begin() + index);
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    updateStepTabWidget(item);
  });

  updateStepTabWidget(item);

  CollapsibleGroupBox * advancedGroupBox = new CollapsibleGroupBox(tr("Advanced parameters"));
  QGridLayout * advancedGroupBoxLayout = new QGridLayout(advancedGroupBox);
  tabLayout->addWidget(advancedGroupBox, 2, 0, 1, 2);

  advancedGroupBoxLayout->addWidget(new QLabel(tr("Cache input file")), 0, 0);
  advancedGroupBoxLayout->addWidget(new QLabel(tr("Cache output file")), 1, 0);

  FilePathWidget * filePath = new FilePathWidget(QString::fromUtf8(model_->getCacheInputFile().c_str()));
  advancedGroupBoxLayout->addWidget(filePath, 0, 1);
  connect(filePath, &FilePathWidget::pathChanged, [ = ](const QString & text)
  {
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setCacheFiles(text.toUtf8().constData(), model_->getCacheOutputFile());
    model_->blockNotification();
  });

  filePath = new FilePathWidget(QString::fromUtf8(model_->getCacheOutputFile().c_str()));
  advancedGroupBoxLayout->addWidget(filePath, 1, 1);
  connect(filePath, &FilePathWidget::pathChanged, [ = ](const QString & text)
  {
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setCacheFiles(model_->getCacheInputFile(), text.toUtf8().constData());
    model_->blockNotification();
  });

  QPushButton * clearButton = new QPushButton(tr("Clear cache"));
  advancedGroupBoxLayout->addWidget(clearButton, 2, 1, Qt::AlignRight);
  connect(clearButton, &QPushButton::clicked, [ = ]()
  {
    if (!model_->getCacheInputFile().empty())
    {
      Sample input(0, model_->getInputDimension());
      input.setDescription(model_->getInputNames());
      input.exportToCSVFile(model_->getCacheInputFile());
    }
    if (!model_->getCacheOutputFile().empty())
    {
      Sample output(0, model_->getOutputDimension());
      output.setDescription(model_->getOutputNames());
      output.exportToCSVFile(model_->getCacheOutputFile());
    }
  });

  advancedGroupBoxLayout->addWidget(new QLabel(tr("Working directory")), 3, 0);
  filePath = new FilePathWidget(QString::fromUtf8(model_->getWorkDir().c_str()), QFileDialog::Directory);
  advancedGroupBoxLayout->addWidget(filePath, 3, 1);
  connect(filePath, &FilePathWidget::pathChanged, [ = ](const QString & text)
  {
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setWorkDir(text.toUtf8().constData());
    model_->blockNotification();
  });

  QCheckBox * keepCheckBox = new QCheckBox(tr("Keep working directory"));
  keepCheckBox->setChecked(!model_->getCleanupWorkDirectory());
  advancedGroupBoxLayout->addWidget(keepCheckBox, 4, 0);
  connect(keepCheckBox, &QCheckBox::toggled, [ = ](bool toggled)
  {
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setCleanupWorkDirectory(!toggled);
    model_->blockNotification();
  });

  QLabel * timeInfo = new QLabel();

  // Tab : Finite difference step definition
  tab = new QWidget;
  tabLayout = new QGridLayout(tab);

  QLabel * label = new QLabel(tr("Finite difference step definition"));
  label->setStyleSheet("QLabel {font: bold;}");
  tabLayout->addWidget(label);

  CopyableTableView * differentiationTableView = new CopyableTableView;
  differentiationTableView->horizontalHeader()->setStretchLastSection(true);

  SpinBoxDelegate * spinBoxDelegate = new SpinBoxDelegate(differentiationTableView);
  spinBoxDelegate->setSpinBoxType(SpinBoxDelegate::differentiationStep);
  differentiationTableView->setItemDelegateForColumn(1, spinBoxDelegate);
  differentiationTableView->setEditTriggers(QTableView::AllEditTriggers);

  DifferentiationTableModel * differentiationTableModel  = new DifferentiationTableModel(item->getPhysicalModel(), differentiationTableView);
  differentiationTableView->setModel(differentiationTableModel);

  // connections
  connect(item, &PhysicalModelItem::inputListDifferentiationChanged, differentiationTableModel, &DifferentiationTableModel::updateData);
  connect(spinBoxDelegate, &SpinBoxDelegate::applyToAllRequested, differentiationTableModel, &DifferentiationTableModel::applyValueToAll);

  tabLayout->addWidget(differentiationTableView);

  label = new QLabel(tr("Gradient values"));
  tabLayout->addWidget(label);

  CopyableTableView * gradientTableView = new CopyableTableView;
  gradientTableView->horizontalHeader()->setStretchLastSection(true);

  GradientTableModel * gradientTableModel  = new GradientTableModel(item->getPhysicalModel(), gradientTableView);
  gradientTableView->setModel(gradientTableModel);

  // connections
  connect(this, &CouplingModelWindow::variableListChanged, gradientTableModel, &GradientTableModel::updateData);


  tabLayout->addWidget(gradientTableView);

  mainTabWidget->addTab(tab, tr("Differentiation"));

  //Summary tab
  tab = new QWidget;
  tabLayout = new QGridLayout(tab);
  CouplingSummaryWidget * summaryTab = new CouplingSummaryWidget(item);
  tabLayout->addWidget(summaryTab);
  connect(summaryTab, &CouplingSummaryWidget::evaluationRequested, this, &CouplingModelWindow::evaluateOutputs);
  mainTabWidget->addTab(tab, tr("Summary"));

  // buttons
  CheckModelButtonGroup *buttons = new CheckModelButtonGroup;

  // - error message label
  errorMessageWidget_ = buttons->getErrorMessageWidget();
  errorMessageWidget_->setHeight(80); // fixed height with scrollbar because evaluation errors can be long (e.g. code tracebacks)

  connect(buttons, &CheckModelButtonGroup::evaluateOutputsRequested, [this, timeInfo, mainTabWidget] ()
  {
    timeInfo->clear();
    QApplication::processEvents();
    evaluateOutputs();
    mainTabWidget->setCurrentIndex(2);
    if(model_->getEvalTime() > 0)
      timeInfo->setText(tr("Elapsed time") + ": "
                        + QtOT::FormatDuration(model_->getEvalTime()));
  });

  connect(buttons, &CheckModelButtonGroup::evaluateGradientRequested, [this, gradientTableModel, mainTabWidget, timeInfo] ()
  {
    timeInfo->clear();
    QApplication::processEvents();
    gradientTableModel->evaluateGradient();
    mainTabWidget->setCurrentIndex(1);
    if (!gradientTableModel->getErrorMessage().isEmpty())
      errorMessageWidget_->setMessage(gradientTableModel->getErrorMessage());
    if(gradientTableModel->getEvalTime() > 0)
      timeInfo->setText(tr("Elapsed time") + ": "
                      + QtOT::FormatDuration(gradientTableModel->getEvalTime()));
  });

  auto * bottomLayout = new QHBoxLayout;
  bottomLayout->addWidget(timeInfo);
  bottomLayout->addWidget(buttons, 1);
  mainLayout->addLayout(bottomLayout);
}

void CouplingModelWindow::updateStepTabWidget(PhysicalModelItem *item)
{
  stepTabWidget_->clear();

  for (UnsignedInteger i = 0; i < model_->getSteps().getSize(); ++i)
  {
    CouplingStepWidget * csWidget = new CouplingStepWidget(item, model_, i);
    stepTabWidget_->addTab(csWidget, tr("Step") + " " + QString::number(i + 1));
  }

  if (stepTabWidget_->count() < 2)
    stepTabWidget_->newTabRequested();

  item->update(nullptr, "inputStepChanged");
  stepTabWidget_->setCurrentIndex(0);
}

void CouplingModelWindow::evaluateOutputs()
{
  ModelEvaluation eval("anEval", model_->clone());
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
    errorMessageWidget_->setMessage(eval.getErrorMessage().c_str());
    model_->setEvalTime(0);
    return;
  }
  if (!outputSample.getSize())
  {
    errorMessageWidget_->setMessage(tr("Not possible to evaluate the outputs"));
    model_->setEvalTime(0);
    return;
  }

  // set output value
  for (UnsignedInteger i = 0; i < outputSample.getDimension(); ++ i)
    model_->setOutputValue(outputSample.getDescription()[i], outputSample(0, i));
  model_->setEvalTime(eval.getElapsedTime());

  // TODO: clear errorWidget_ if model modification after an error message
}


// table model to list inputs of a step

InTableModel::InTableModel(CouplingPhysicalModel *model, const int indStep, const int indFile, QWidget *parent)
  : QAbstractTableModel(parent)
  , model_(model)
  , indStep_(indStep)
  , indFile_(indFile)
{
}

CouplingInputFile InTableModel::getInputFile() const
{
  return model_->getSteps()[indStep_].getInputFiles()[indFile_];
}

int InTableModel::rowCount(const QModelIndex & /*parent*/) const
{
  return getInputFile().getVariableNames().getSize();
}

int InTableModel::columnCount(const QModelIndex & /*parent*/) const
{
  return 5;
}

Qt::ItemFlags InTableModel::flags(const QModelIndex & index) const
{
  // TODO value of output variable not editable?
  return Qt::ItemIsEditable | QAbstractTableModel::flags(index);
}

QVariant InTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
  if (role == Qt::DisplayRole && orientation == Qt::Horizontal)
  {
    switch (section)
    {
      case 0:
        return tr("Name");
      case 1:
        return tr("Description");
      case 2:
        return tr("Token");
      case 3:
        return tr("Value");
      case 4:
        return tr("Format");
    }
  }
  return QAbstractTableModel::headerData(section, orientation, role);
}

QVariant InTableModel::data(const QModelIndex & index, int role) const
{
  if (!index.isValid())
    return QVariant();

  if (role == Qt::DisplayRole || role == Qt::EditRole)
  {
    const String inName(getInputFile().getVariableNames()[index.row()]);
    switch (index.column())
    {
      case 0:
        return QString::fromUtf8(inName.c_str());
      case 1:
      {
        if (model_->hasInputNamed(inName))
          return QString::fromUtf8(model_->getInputByName(inName).getDescription().c_str());
        else if (model_->hasOutputNamed(inName))
          return QString::fromUtf8(model_->getOutputByName(inName).getDescription().c_str());
        return QVariant();
      }
      case 2:
        return QString::fromUtf8(getInputFile().getTokens()[index.row()].c_str());
      case 3:
      {
        if (model_->hasInputNamed(inName))
          return QString::number(model_->getInputByName(inName).getValue(), 'g', StudyTreeViewModel::DefaultSignificantDigits);
        else if (model_->hasOutputNamed(inName))
        {
          Output output(model_->getOutputByName(inName));
          if (!output.hasBeenComputed())
            return QString("?");
          return QString::number(output.getValue(), 'g', StudyTreeViewModel::DefaultSignificantDigits);
        }
        return QVariant();
      }
      case 4:
      {
        return QString::fromUtf8(getInputFile().getFormats()[index.row()].c_str());
      }
    }
  }
  return QVariant();
}

bool InTableModel::setData(const QModelIndex & index, const QVariant & value, int role)
{
  if (!index.isValid() || role != Qt::EditRole)
    return false;

  CouplingInputFile inFile(getInputFile());
  const String inName(inFile.getVariableNames()[index.row()]);

  switch (index.column())
  {
    case 0:
    {
      String newname = value.toString().toUtf8().constData();
      if (inName == newname)
        return true;
      if (value.toString().isEmpty())
        return false;

      const bool isInput = model_->hasInputNamed(inName);

      const String description(isInput ? model_->getInputByName(inName).getDescription() : "");
      const double varValue = isInput ? model_->getInputByName(inName).getValue() : 0.;

      Description names(inFile.getVariableNames());
      names[index.row()] = newname;
      inFile.setVariables(names, inFile.getTokens(), inFile.getFormats());
      updateModel(inFile);

      if (model_->hasInputNamed(newname))
      {
        model_->blockNotification("PhysicalModelDefinitionItem");
        model_->setInputDescription(newname, description);
        model_->setInputValue(newname, varValue);
        model_->blockNotification();
      }

      break;
    }
    case 1:
    {
      // the variable can be an output of another command
      const bool isInput = model_->hasInputNamed(inName);
      const String description(isInput ? model_->getInputByName(inName).getDescription() : model_->getOutputByName(inName).getDescription());
      if (description == value.toString().toUtf8().constData())
        return true;
      model_->blockNotification("PhysicalModelDefinitionItem");
      if (isInput)
        model_->setInputDescription(inName, value.toString().toUtf8().constData());
      else
        model_->setOutputDescription(inName, value.toString().toUtf8().constData());
      model_->blockNotification();
      break;
    }
    case 2:
    {
      String newtoken = value.toString().toUtf8().constData();
      if (inFile.getTokens()[index.row()] == newtoken)
        return true;
      if (value.toString().isEmpty())
        return false;

      Description tokens(inFile.getTokens());
      tokens[index.row()] = newtoken;
      inFile.setVariables(inFile.getVariableNames(), tokens, inFile.getFormats());
      updateModel(inFile);
      break;
    }
    case 3:
    {
      const bool isInput = model_->hasInputNamed(inName);
      const double varValue(isInput ? model_->getInputByName(inName).getValue() : model_->getOutputByName(inName).getValue());
      if (varValue == value.toDouble())
        return true;

      const String name(isInput ? model_->getInputByName(inName).getName() : model_->getOutputByName(inName).getName());
      model_->blockNotification("PhysicalModelDefinitionItem");
      if (isInput)
        model_->setInputValue(name, value.toDouble());
      else
        model_->setOutputValue(name, value.toDouble());
      model_->blockNotification();
      break;
    }
    case 4:
    {
      String newformat = value.toString().toUtf8().constData();
      if(newformat.empty())
        newformat = "{}";
      if (inFile.getFormats()[index.row()] == newformat)
        return true;

      Description formats(inFile.getFormats());
      formats[index.row()] = newformat;
      inFile.setVariables(inFile.getVariableNames(), inFile.getTokens(), formats);
      updateModel(inFile);
      break;
    }
  }
  emit dataChanged(index, QAbstractTableModel::index(index.row(), 3));
  return true;
}

void InTableModel::updateData()
{
  beginResetModel();
  endResetModel();
  emit dataChanged(QModelIndex(), QModelIndex());
}

void InTableModel::updateModel(const CouplingInputFile &file)
{
  CouplingStepCollection csColl(model_->getSteps());
  CouplingInputFileCollection cinColl(csColl[indStep_].getInputFiles());
  cinColl[indFile_] = file;
  csColl[indStep_].setInputFiles(cinColl);
  model_->blockNotification("PhysicalModelDefinitionItem");
  model_->setSteps(csColl);
  model_->blockNotification();
}

void InTableModel::addLine()
{
  int i = 0;
  while (model_->hasInputNamed('X' + (OSS() << i).str()))
    ++i;

  CouplingInputFile inFile(getInputFile());
  Description names(inFile.getVariableNames());
  Description tokens(inFile.getTokens());
  Description formats(inFile.getFormats());
  names.add('X' + (OSS() << i).str());
  tokens.add("@X" + (OSS() << i).str());
  formats.add("{}");

  inFile.setVariables(names, tokens, formats);
  updateModel(inFile);

  updateData();
}


void InTableModel::removeLine()
{
  QTableView * tableView = static_cast<QTableView*>(parent());
  if (!tableView || !tableView->selectionModel() || !tableView->selectionModel()->hasSelection())
    return;

  QModelIndex index = tableView->selectionModel()->currentIndex();

  CouplingInputFile inFile(getInputFile());
  Description names(inFile.getVariableNames());
  Description tokens(inFile.getTokens());
  Description formats(inFile.getFormats());
  names.erase(names.begin() + index.row());
  tokens.erase(tokens.begin() + index.row());
  formats.erase(formats.begin() + index.row());

  inFile.setVariables(names, tokens, formats);
  updateModel(inFile);

  updateData();
}

// table model to list outputs of a step

OutTableModel::OutTableModel(CouplingPhysicalModel *model, const int indStep, const int indFile, QWidget *parent)
  : QAbstractTableModel(parent)
  , model_(model)
  , indStep_(indStep)
  , indFile_(indFile)
{
}

CouplingOutputFile OutTableModel::getOutputFile() const
{
  return model_->getSteps()[indStep_].getOutputFiles()[indFile_];
}

int OutTableModel::rowCount(const QModelIndex & /*parent*/) const
{
  return getOutputFile().getVariableNames().getSize();
}

int OutTableModel::columnCount(const QModelIndex & /*parent*/) const
{
  return 7;
}

Qt::ItemFlags OutTableModel::flags(const QModelIndex & index) const
{
  // TODO value column not editable
  return Qt::ItemIsEditable | QAbstractTableModel::flags(index);
}

QVariant OutTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
  if (role == Qt::DisplayRole && orientation == Qt::Horizontal)
  {
    switch (section)
    {
      case 0:
        return tr("Name");
      case 1:
        return tr("Description");
      case 2:
        return tr("Token");
      case 3:
        return tr("Skip Token");
      case 4:
        return tr("Skip Line");
      case 5:
        return tr("Skip Column");
      case 6:
        return tr("Value");
    }
  }
  return QAbstractTableModel::headerData(section, orientation, role);
}

QVariant OutTableModel::data(const QModelIndex & index, int role) const
{
  if (!index.isValid())
    return QVariant();

  if (role == Qt::DisplayRole || role == Qt::EditRole)
  {
    const String outName(getOutputFile().getVariableNames()[index.row()]);
    switch (index.column())
    {
      case 0:
        return QString::fromUtf8(outName.c_str());
      case 1:
        return QString::fromUtf8(model_->getOutputByName(outName).getDescription().c_str());
      case 2:
        return QString::fromUtf8(getOutputFile().getTokens()[index.row()].c_str());
      case 3:
        return QString::number(getOutputFile().getSkipTokens()[index.row()], 'g', StudyTreeViewModel::DefaultSignificantDigits);
      case 4:
        return QString::number(getOutputFile().getSkipLines()[index.row()], 'g', StudyTreeViewModel::DefaultSignificantDigits);
      case 5:
        return QString::number(getOutputFile().getSkipColumns()[index.row()], 'g', StudyTreeViewModel::DefaultSignificantDigits);
      case 6:
      {
        Output output(model_->getOutputByName(outName));
        if (!output.hasBeenComputed())
          return QString("?");
        return QString::number(output.getValue(), 'g', StudyTreeViewModel::DefaultSignificantDigits);
      }
    }
  }
  return QVariant();
}

bool OutTableModel::setData(const QModelIndex & index, const QVariant & value, int role)
{
  if (!index.isValid() || role != Qt::EditRole)
    return false;

  CouplingOutputFile outFile(getOutputFile());
  const String outName(outFile.getVariableNames()[index.row()]);
  Output output(model_->getOutputByName(outName));
  switch (index.column())
  {
    case 0:
    {
      String newname = value.toString().toUtf8().constData();
      if (outName == newname)
        return true;
      if (value.toString().isEmpty())
        return false;
      const String description(output.getDescription());
      const double varValue = output.getValue();

      Description names(outFile.getVariableNames());
      names[index.row()] = newname;
      outFile.setVariables(names, outFile.getTokens(), outFile.getSkipTokens(), outFile.getSkipLines(), outFile.getSkipColumns());
      updateModel(outFile);

      model_->blockNotification("PhysicalModelDefinitionItem");
      model_->setOutputDescription(newname, description);
      model_->setOutputValue(newname, varValue);
      model_->blockNotification();

//     TODO?  emit errorMessageChanged("");
      break;
    }
    case 1:
    {
      if (output.getDescription() == value.toString().toUtf8().constData())
        return true;
//     TODO?  emit errorMessageChanged("");
      model_->blockNotification("PhysicalModelDefinitionItem");
      model_->setOutputDescription(output.getName(), value.toString().toUtf8().constData());
      model_->blockNotification();
      break;
    }
    case 2:
    {
      String newtoken = value.toString().toUtf8().constData();
      if (outFile.getTokens()[index.row()] == newtoken)
        return true;

      Description tokens(outFile.getTokens());
      tokens[index.row()] = newtoken;
      outFile.setVariables(outFile.getVariableNames(), tokens, outFile.getSkipTokens(), outFile.getSkipLines(), outFile.getSkipColumns());
      updateModel(outFile);
      break;
    }
    case 3:
    {
      if (outFile.getSkipTokens()[index.row()] == value.toDouble())
        return true;

      Point skipTokens(outFile.getSkipTokens());
      skipTokens[index.row()] = value.toDouble();
      outFile.setVariables(outFile.getVariableNames(), outFile.getTokens(), skipTokens, outFile.getSkipLines(), outFile.getSkipColumns());
      updateModel(outFile);
      break;
    }
    case 4:
    {
      if (outFile.getSkipLines()[index.row()] == value.toDouble())
        return true;

      Point skipLines(outFile.getSkipLines());
      skipLines[index.row()] = value.toDouble();
      outFile.setVariables(outFile.getVariableNames(), outFile.getTokens(), outFile.getSkipTokens(), skipLines, outFile.getSkipColumns());
      updateModel(outFile);
      break;
    }
    case 5:
    {
      if (outFile.getSkipColumns()[index.row()] == value.toDouble())
        return true;

      Point skipColumns(outFile.getSkipColumns());
      skipColumns[index.row()] = value.toDouble();
      outFile.setVariables(outFile.getVariableNames(), outFile.getTokens(), outFile.getSkipTokens(), outFile.getSkipLines(), skipColumns);
      updateModel(outFile);
      break;
    }
  }
  emit dataChanged(index, index);
  return true;
}

void OutTableModel::updateData()
{
  beginResetModel();
  endResetModel();
  emit dataChanged(QModelIndex(), QModelIndex());
}

void OutTableModel::updateModel(const CouplingOutputFile &file)
{
  CouplingStepCollection csColl(model_->getSteps());
  CouplingOutputFileCollection coutColl(csColl[indStep_].getOutputFiles());
  coutColl[indFile_] = file;
  csColl[indStep_].setOutputFiles(coutColl);
  model_->blockNotification("PhysicalModelDefinitionItem");
  model_->setSteps(csColl);
  model_->blockNotification();
}

void OutTableModel::addLine()
{
  int i = 0;
  while (model_->hasOutputNamed('Y' + (OSS() << i).str()))
    ++i;

  CouplingOutputFile outFile(getOutputFile());
  Description names(outFile.getVariableNames());
  Description tokens(outFile.getTokens());
  Point skipLine(outFile.getSkipLines());
  Point skipCol(outFile.getSkipColumns());
  Point skipTokens(outFile.getSkipTokens());
  names.add('Y' + (OSS() << i).str());
  tokens.add('Y' + (OSS() << i).str() + '=');
  skipLine.add(0.);
  skipCol.add(0.);
  skipTokens.add(0.);

  outFile.setVariables(names, tokens, skipTokens, skipLine, skipCol);
  updateModel(outFile);

  updateData();
}

void OutTableModel::removeLine()
{
  QTableView * tableView = static_cast<QTableView*>(parent());
  if (!tableView || !tableView->selectionModel() || !tableView->selectionModel()->hasSelection())
    return;

  QModelIndex index = tableView->selectionModel()->currentIndex();

  CouplingOutputFile outFile(getOutputFile());
  Description names(outFile.getVariableNames());
  Description tokens(outFile.getTokens());
  Point skipTokens(outFile.getSkipTokens());
  Point skipLine(outFile.getSkipLines());
  Point skipCol(outFile.getSkipColumns());
  names.erase(names.begin() + index.row());
  tokens.erase(tokens.begin() + index.row());
  skipTokens.erase(skipTokens.begin() + index.row());
  skipLine.erase(skipLine.begin() + index.row());
  skipCol.erase(skipCol.begin() + index.row());

  outFile.setVariables(names, tokens, skipTokens, skipLine, skipCol);
  updateModel(outFile);

  updateData();
}

// Widget for Coupling Input file

CouplingInputFileWidget::CouplingInputFileWidget(const PhysicalModelItem *item, 
  CouplingPhysicalModel *model, 
  const int indStep, 
  const int indFile, 
  QWidget *parent)
  : QWidget(parent)
  , model_(model)
  , indStep_(indStep)
  , indFile_(indFile)
{
  QGridLayout * layout = new QGridLayout(this);

  int row = -1;

  // template file path
  QLabel * templateFileLabel = new QLabel(tr("Template file (absolute)"));
  layout->addWidget(templateFileLabel, ++row, 0);

  FilePathWidget * templateFileLineEdit = new FilePathWidget(model->getSteps()[indStep].getInputFiles()[indFile].getPath().c_str());
  templateFileLineEdit->checkFileExists();
  layout->addWidget(templateFileLineEdit, row, 1);

  // input model file path
  QLabel * fileLabel = new QLabel(tr("Configured file (relative)"));
  layout->addWidget(fileLabel, ++row, 0);

  QLineEdit * fileLineEdit = new QLineEdit;
  fileLineEdit->setText(model->getSteps()[indStep].getInputFiles()[indFile].getConfiguredPath().c_str());
  layout->addWidget(fileLineEdit, row, 1);

  // input variable table
  QTableView * inTableView = new QTableView;
  inTableView->horizontalHeader()->setStretchLastSection(true);
  layout->addWidget(inTableView, ++row, 0, 1, 3);
  AddRemoveWidget * addRemoveWidget = new AddRemoveWidget;
  layout->addWidget(addRemoveWidget, ++row, 1, 1, 2, Qt::AlignRight);

  InTableModel * inTableModel = new InTableModel(model, indStep, indFile, inTableView);
  inTableView->setModel(inTableModel);
  inTableView->setItemDelegateForColumn(0, new LineEditWithQValidatorDelegate(inTableView));

  connect(addRemoveWidget, &AddRemoveWidget::addRequested, inTableModel, &InTableModel::addLine);
  connect(addRemoveWidget, &AddRemoveWidget::removeRequested, inTableModel, &InTableModel::removeLine);
  connect(inTableModel, &InTableModel::dataChanged, item, &PhysicalModelItem::inputListDifferentiationChanged);
  connect(item, &PhysicalModelItem::outputChanged, inTableModel, &InTableModel::updateData);

  connect(inTableModel, &InTableModel::dataChanged, this, &CouplingInputFileWidget::variableListChanged); // indirectly connected to gradientTableModel->updataData at line 213

  inTableView->setDisabled(templateFileLineEdit->text().isEmpty() || fileLineEdit->text().isEmpty());
  addRemoveWidget->setDisabled(templateFileLineEdit->text().isEmpty() || fileLineEdit->text().isEmpty());

  connect(templateFileLineEdit, &FilePathWidget::pathChanged, 
    [this, templateFileLineEdit, inTableView, fileLineEdit, addRemoveWidget] (const QString & text)
  {
    templateFileLineEdit->checkFileExists();

    inTableView->setDisabled(text.isEmpty() || fileLineEdit->text().isEmpty());
    addRemoveWidget->setDisabled(text.isEmpty() || fileLineEdit->text().isEmpty());

    // update model
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingInputFileCollection inColl(cs.getInputFiles());

    inColl[indFile_].setPath(text.toUtf8().constData());
    cs.setInputFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();

    // refresh configured path in case it was uninitialized
    fileLineEdit->setText(inColl[indFile_].getConfiguredPath().c_str());
  });

  connect(fileLineEdit, &QLineEdit::editingFinished, 
    [this, fileLineEdit, inTableView, templateFileLineEdit, addRemoveWidget]()
  {
    if (QFileInfo(fileLineEdit->text()).isAbsolute())
      fileLineEdit->setText(QFileInfo(fileLineEdit->text()).fileName());

    inTableView->setDisabled(templateFileLineEdit->text().isEmpty() || fileLineEdit->text().isEmpty());
    addRemoveWidget->setDisabled(templateFileLineEdit->text().isEmpty() || fileLineEdit->text().isEmpty());
    
    // update model
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingInputFileCollection inColl(cs.getInputFiles());

    inColl[indFile_].setConfiguredPath(fileLineEdit->text().toUtf8().constData());
    cs.setInputFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  QPushButton * checkTemplateButton = new QPushButton(tr("Check template file"));
  checkTemplateButton->minimumSizeHint();
  layout->addWidget(checkTemplateButton, row, 0);
  CollapsibleGroupBox * inputLayoutBox = new CollapsibleGroupBox(tr("Template/input comparison"));
  layout->addWidget(inputLayoutBox, ++row, 0, 1, 3);
  QHBoxLayout * inputLayout = new QHBoxLayout(inputLayoutBox);
  temTextLabel_ = new QLabel("");
  simTextLabel_ = new QLabel("");
  temTextLabel_->setTextFormat(Qt::AutoText);
  simTextLabel_->setTextFormat(Qt::AutoText);
  inputLayout->addWidget(temTextLabel_, 0, Qt::AlignTop);
  inputLayout->addWidget(simTextLabel_, 1, Qt::AlignTop);
  inputLayout->setStretch(0, 1);
  inputLayout->setStretch(1, 1);

  connect(checkTemplateButton, &QPushButton::clicked, this, &CouplingInputFileWidget::checkTemplate);
}

void CouplingInputFileWidget::checkTemplate()
{
  temTextLabel_->clear();
  temTextLabel_->setStyleSheet("");
  simTextLabel_->clear();

  CouplingStepCollection csColl(model_->getSteps());
  CouplingStep cs(csColl[indStep_]);
  CouplingInputFileCollection inColl(cs.getInputFiles());

  QFileInfo temFile(inColl[indFile_].getPath().c_str());
  QFileInfo simFile(QDir::temp().absolutePath() + "/" + inColl[indFile_].getConfiguredPath().c_str());

  VariableCollection varColl;
  const InputCollection inVar = model_->getInputs();
  const OutputCollection outVar = model_->getOutputs();

  for(UnsignedInteger i = 0; i < inVar.getSize(); ++i)
    varColl.add(Variable(inVar[i].getName(), inVar[i].getValue(), inVar[i].getDescription()));
  for(UnsignedInteger i = 0; i < outVar.getSize(); ++i)
    varColl.add(Variable(outVar[i].getName(), outVar[i].getValue(), outVar[i].getDescription()));

  if(!temFile.exists())
    temTextLabel_->setText(tr("Template file not found") + "\n");
  else if(!temFile.isReadable())
    temTextLabel_->setText(tr("Template file not readable") + "\n");
  else
  {
    try
    {
      inColl[indFile_].simulateInput(varColl);
    }
    catch (const std::exception & ex)
    {
      temTextLabel_->setStyleSheet("QLabel {color: red;} QLabel::disabled{color: darkgray;}");
      temTextLabel_->setText(ex.what());
      return;
    }
    QString temText(readFile(temFile));
    QString simText(readFile(simFile));
    compareFiles(temText, simText);

    temTextLabel_->setText(temText);
    simTextLabel_->setText(simText);
  }
}

void CouplingInputFileWidget::compareFiles(const QString & s1, QString & s2) const
{
  QList<QString> l1 = s1.split("\n");
  QList<QString> l2 = s2.split("\n");
  assert(l1.size() == l2.size());
  s2.clear();
  for(int i = 0; i < l1.size(); ++i)
  {
    if(l1[i] != l2[i])
    {
      l2[i].replace(l2[i], QString("<font color=\"blue\">" + l2[i].toHtmlEscaped() + "</font>"));
      s2.append(l2[i] + "<br>");
    }
    else
    {
      s2.append(l2[i].toHtmlEscaped() + "<br>");
    }
  }
}

QString CouplingInputFileWidget::readFile(const QFileInfo & fname) const
{
  QFile file(fname.filePath());
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    return "Reading error for " + fname.filePath() + "\n";

  QTextStream in(&file);
  QString lines;
  while(!in.atEnd())
  {
    lines += in.readLine() + "\n";
  }
  file.close();
  return lines;
}

// Widget for Coupling Resource file ( <=> Coupling input file without template path )

CouplingResourceFileWidget::CouplingResourceFileWidget(CouplingPhysicalModel *model, const int indStep, QWidget *parent)
  : QWidget(parent)
  , model_(model)
  , indStep_(indStep)
{
  QGridLayout * resGroupBoxLayout = new QGridLayout(this);
  resGroupBoxLayout->setContentsMargins(0, 0, 0, 0);

  tableWidget_ = new QTableWidget(0, 3);
  QHeaderView * headerView = new QHeaderView(Qt::Horizontal, tableWidget_);
  tableWidget_->setHorizontalHeader(headerView);
  headerView->setSectionResizeMode(0, QHeaderView::Stretch);
  headerView->setSectionResizeMode(1, QHeaderView::Fixed);
  headerView->setSectionResizeMode(2, QHeaderView::Fixed);
  headerView->hide();
  resGroupBoxLayout->addWidget(tableWidget_, 0, 0);
  AddRemoveWidget * addRemoveWidget = new AddRemoveWidget;
  resGroupBoxLayout->addWidget(addRemoveWidget, 1, 0, Qt::AlignRight);

  updateTable();
  connect(tableWidget_, &QTableWidget::itemChanged, [=](QTableWidgetItem * item)
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingResourceFileCollection inColl(cs.getResourceFiles());

    const QString fileName = item->data(Qt::DisplayRole).toString();
    inColl[item->data(Qt::UserRole).toInt()].setPath(fileName.toUtf8().constData());
    item->setData(Qt::BackgroundRole, QColor(QFile(fileName).exists() ? "white" : "orange"));

    cs.setResourceFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  connect(addRemoveWidget, &AddRemoveWidget::addRequested, [=]()
  {
    CouplingStepCollection csColl(model->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingResourceFileCollection inColl(cs.getResourceFiles());

    inColl.add(CouplingResourceFile());
    cs.setResourceFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();

    const int row = tableWidget_->rowCount();
    tableWidget_->setRowCount(row + 1);

    QTableWidgetItem * newItem = new QTableWidgetItem;
    newItem->setData(Qt::UserRole, (int)inColl.getSize() - 1);
    tableWidget_->setItem(row, 0, newItem);

    QToolButton * tb = new QToolButton;
    tb->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon));
    tb->setToolTip(tr("Add a file"));
    tableWidget_->setCellWidget(row, 1, tb);
    tableWidget_->horizontalHeader()->resizeSection(1, tb->width());
    connect(tb, &QToolButton::clicked, [ = ]()
    {
      editResource(newItem, true);
    });
    tb = new QToolButton;
    tb->setIcon(QApplication::style()->standardIcon(QStyle::SP_DirIcon));
    tb->setToolTip(tr("Add a directory"));
    tableWidget_->setCellWidget(row, 2, tb);
    tableWidget_->horizontalHeader()->resizeSection(2, tb->width());
    connect(tb, &QToolButton::clicked, [ = ]()
    {
      editResource(newItem, false);
    });

  });
  connect(addRemoveWidget, &AddRemoveWidget::removeRequested, [ = ]()
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingResourceFileCollection inColl(cs.getResourceFiles());

    inColl.erase(inColl.begin() + tableWidget_->selectionModel()->currentIndex().data(Qt::UserRole).toInt());
    cs.setResourceFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    // emit signal to the parent widget in order to rebuild widgets
    // (because we want to update the input file index in all widgets)
    emit couplingResourceCollectionModified();
  });
}


void CouplingResourceFileWidget::updateTable()
{
  // remove all rows
  tableWidget_->clear();
  tableWidget_->setRowCount(0);

  // fill in the table
  CouplingStep cs(model_->getSteps()[indStep_]);
  if (cs.getResourceFiles().getSize())
  {
    int row = -1;
    for (UnsignedInteger i = 0; i < cs.getResourceFiles().getSize(); ++i)
    {
      if (!cs.getResourceFiles()[i].getPath().empty())
      {
        ++row;
        tableWidget_->setRowCount(row + 1);

        const QString fileName = QString::fromStdString(cs.getResourceFiles()[i].getPath());
        QTableWidgetItem * newItem = new QTableWidgetItem(fileName);
        newItem->setData(Qt::UserRole, int(i));
        newItem->setData(Qt::BackgroundRole, QColor(QFile(fileName).exists() ? "white" : "orange"));

        tableWidget_->setItem(row, 0, newItem);

        QToolButton * tb = new QToolButton;
        tb->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon));
        tb->setToolTip(tr("Add a file"));
        tableWidget_->setCellWidget(row, 1, tb);
        connect(tb, &QToolButton::clicked, [ = ]()
        {
          editResource(newItem, true);
        });
        tb = new QToolButton;
        tb->setIcon(QApplication::style()->standardIcon(QStyle::SP_DirIcon));
        tb->setToolTip(tr("Add a directory"));
        tableWidget_->setCellWidget(row, 2, tb);
        //tableWidget_->horizontalHeader()->resizeSection(2, tb->width());
        connect(tb, &QToolButton::clicked, [ = ]()
        {
          editResource(newItem, false);
        });
      }
    }
  }
}

void CouplingResourceFileWidget::editResource(QTableWidgetItem * newItem, bool isFile)
{
  QFileDialog* dlg = new QFileDialog(this);
  QString filter;
  if (isFile)
  {
    filter = tr("Any file (*)");
    dlg->setFileMode(QFileDialog::AnyFile);
  }
  else
  {
    filter = tr("Choose directory");
    dlg->setFileMode(QFileDialog::Directory);
  }
  dlg->setOption(QFileDialog::DontUseNativeDialog, true);
  dlg->setNameFilter(filter);
  QString fileName;
  if(dlg->exec())
    fileName = dlg->selectedFiles()[0];

  if (fileName.isEmpty())
    return;

  FileTools::SetCurrentDir(fileName);
  newItem->setData(Qt::DisplayRole, fileName);

  CouplingStepCollection csColl(model_->getSteps());
  CouplingStep cs(csColl[indStep_]);
  CouplingResourceFileCollection inColl(cs.getResourceFiles());

  inColl[newItem->data(Qt::UserRole).toInt()].setPath(newItem->data(Qt::DisplayRole).toString().toUtf8().constData());
  cs.setResourceFiles(inColl);
  csColl[indStep_] = cs;
  model_->blockNotification("PhysicalModelDefinitionItem");
  model_->setSteps(csColl);
  model_->blockNotification();
  emit couplingResourceCollectionModified();
}

// Widget for Coupling Output file

CouplingOutputFileWidget::CouplingOutputFileWidget(PhysicalModelItem *item, CouplingPhysicalModel *model, const int indStep, const int indFile, QWidget *parent)
  : QWidget(parent)
{
  QGridLayout * layout = new QGridLayout(this);
  int row = -1;

  // output file path
  QLabel * outFileLabel = new QLabel(tr("Output file (relative)"));
  layout->addWidget(outFileLabel, ++row, 0);

  QLineEdit * outFileLineEdit = new QLineEdit;
  layout->addWidget(outFileLineEdit, row, 1);
  outFileLineEdit->setText(model->getSteps()[indStep].getOutputFiles()[indFile].getPath().c_str());

  // input variables table
  QTableView * outTableView = new QTableView;
  outTableView->horizontalHeader()->setStretchLastSection(true);
  layout->addWidget(outTableView, ++row, 0, 1, 2);
  AddRemoveWidget * addRemoveWidget = new AddRemoveWidget;
  layout->addWidget(addRemoveWidget, ++row, 1, Qt::AlignRight);

  OutTableModel * outTableModel = new OutTableModel(model, indStep, indFile, outTableView);
  outTableView->setModel(outTableModel);
  outTableView->setItemDelegateForColumn(0, new LineEditWithQValidatorDelegate(outTableView));

  connect(addRemoveWidget, &AddRemoveWidget::addRequested, outTableModel, &OutTableModel::addLine);
  connect(addRemoveWidget, &AddRemoveWidget::removeRequested, outTableModel, &OutTableModel::removeLine);
  connect(outTableModel, &OutTableModel::dataChanged, item, &PhysicalModelItem::inputListDifferentiationChanged);
  connect(item, &PhysicalModelItem::outputChanged, outTableModel, &OutTableModel::updateData);

  connect(outTableModel, &OutTableModel::dataChanged, this, &CouplingOutputFileWidget::variableListChanged);


  outTableView->setDisabled(outFileLineEdit->text().isEmpty());
  addRemoveWidget->setDisabled(outFileLineEdit->text().isEmpty());

  connect(outFileLineEdit, &QLineEdit::editingFinished, [ = ]()
  {
    if (QFileInfo(outFileLineEdit->text()).isAbsolute())
      outFileLineEdit->setText(QFileInfo(outFileLineEdit->text()).fileName());

    outTableView->setDisabled(outFileLineEdit->text().isEmpty());
    addRemoveWidget->setDisabled(outFileLineEdit->text().isEmpty());

    CouplingStepCollection csColl(model->getSteps());
    CouplingStep cs(csColl[indStep]);
    CouplingOutputFileCollection outColl(cs.getOutputFiles());

    outColl[indFile].setPath(outFileLineEdit->text().toUtf8().constData());
    cs.setOutputFiles(outColl);
    csColl[indStep] = cs;
    model->blockNotification("PhysicalModelDefinitionItem");
    model->setSteps(csColl);
    model->blockNotification();
  });

  QPushButton * checkButton = new QPushButton(tr("Check output"));
  layout->addWidget(checkButton, row, 0, Qt::AlignLeft);
  QLabel * textLabel = new QLabel("");
  connect(checkButton, &QToolButton::clicked, [ = ]()
  {
    layout->addWidget(textLabel, row + 1, 0, Qt::AlignLeft);
    QFileDialog * dlg = new QFileDialog(this);
    dlg->setFileMode(QFileDialog::AnyFile);
    dlg->setOption(QFileDialog::DontUseNativeDialog, true);
    if (dlg->exec())
    {
      QString fileName = dlg->selectedFiles()[0];
      CouplingOutputFileCollection outColl(model->getSteps()[indStep].getOutputFiles());
      textLabel->setText(QString::fromStdString(outColl[indFile].checkOutputFile(fileName.toStdString(), model->getSteps()[indStep].getEncoding())));
    }
  });
}

// Widget for Coupling Step

CouplingStepWidget::CouplingStepWidget(PhysicalModelItem *item, CouplingPhysicalModel *model, const int indStep, QWidget *parent)
  : QWidget(parent)
  , item_(item)
  , model_(model)
  , indStep_(indStep)
{
  auto * widgetLayout = new QGridLayout(this);

  auto * scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);
  widgetLayout->addWidget(scrollArea);

  auto * mainWidget = new QWidget;
  auto * mainLayout = new QVBoxLayout(mainWidget);
  scrollArea->setWidget(mainWidget);

  auto * stepTabWidget = new QTabWidget;
  mainLayout->addWidget(stepTabWidget);

  setupCommandTab(stepTabWidget);
  setupInputTab(stepTabWidget);
  setupResourceTab(stepTabWidget);
  updateInputFileWidgets(item);
  setupOutputTab(stepTabWidget);
  setupAdditionalProcessingTab(stepTabWidget);

  mainLayout->addStretch();
}

void CouplingStepWidget::setupCommandTab(QTabWidget *stepTabWidget)
{
  auto * tab = new QWidget;
  stepTabWidget->addTab(tab, tr("Command"));

  auto * comTabLayout = new QGridLayout(tab);
  comTabLayout->addWidget(new QLabel(tr("Command")), 0, 0);

  auto * commandLineEdit = new QLineEdit(QString::fromUtf8(model_->getSteps()[indStep_].getCommand().c_str()));
  commandLineEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("([^\r\n]*)")));
  comTabLayout->addWidget(commandLineEdit, 0, 1);
  if (!commandLineEdit->hasAcceptableInput())
    commandLineEdit->setStyleSheet("color: red");
  connect(commandLineEdit, &QLineEdit::editingFinished, [this, commandLineEdit]()
  {
    commandLineEdit->setStyleSheet("");
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    cs.setCommand(commandLineEdit->text().toUtf8().constData());
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  auto * checkBox = new QCheckBox(tr("Shell command"));
  comTabLayout->addWidget(checkBox, 1, 0, 1, 2);
  checkBox->setChecked(model_->getSteps()[indStep_].getIsShell());
  connect(checkBox, &QCheckBox::toggled, [this](bool toggled)
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    cs.setIsShell(toggled);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  auto * ansysTb = new QPushButton(QIcon(":/images/workbench32X32.png"),
                                          tr("Run ansys wizard"), this);
  comTabLayout->addWidget(ansysTb, 2, 0);

  auto * advGroupBox = new CollapsibleGroupBox(tr("Advanced"));
  auto * advGroupBoxLayout = new QGridLayout(advGroupBox);
  comTabLayout->addWidget(advGroupBox, 3, 0, 1, 2);

  advGroupBoxLayout->addWidget(new QLabel(tr("Timeout (s)")), 0, 0);
  auto * timeOutVal = new DoubleSpinBox();
  timeOutVal->setMinimum(-1);
  timeOutVal->setValue(model_->getSteps()[indStep_].getTimeOut());
  advGroupBoxLayout->addWidget(timeOutVal, 0, 1);
  connect(timeOutVal, QOverload<double>::of(&DoubleSpinBox::valueChanged), [this](const double & val)
  {
    CouplingStepCollection csColl(model_->getSteps());
    csColl[indStep_].setTimeOut(val);
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  advGroupBoxLayout->addWidget(new QLabel(tr("I/O Encoding")), 1, 0);
  auto * encodingBox = new QComboBox();
  encodingBox->insertItem(0, QString::fromStdString("utf-8"));
  encodingBox->insertItem(1, QString::fromStdString("latin-1"));
  int index = encodingBox->findText(QString::fromStdString(model_->getSteps()[indStep_].getEncoding()));
  if (index != -1)
    encodingBox->setCurrentIndex(index);
  advGroupBoxLayout->addWidget(encodingBox, 1, 1);
  connect(encodingBox, &QComboBox::currentTextChanged, [this](const QString & enc)
  {
    CouplingStepCollection csColl(model_->getSteps());
    csColl[indStep_].setEncoding(enc.toUtf8().constData());
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  auto * envTableView = new QTableView;
  envTableView->horizontalHeader()->setStretchLastSection(true);
  envTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  advGroupBoxLayout->addWidget(envTableView, 2, 0, 1, 2);
  auto * addRemoveWidget = new AddRemoveWidget;
  advGroupBoxLayout->addWidget(addRemoveWidget, 3, 1, 1, 2, Qt::AlignRight);

  CouplingStep cs(model_->getSteps()[indStep_]);
  auto * envTableModel = new EnvironmentTableModel(cs, envTableView);
  envTableView->setModel(envTableModel);
  connect(addRemoveWidget, &AddRemoveWidget::addRequested, envTableModel, &EnvironmentTableModel::addLine);
  connect(addRemoveWidget, &AddRemoveWidget::removeRequested, envTableModel, &EnvironmentTableModel::removeLine);
  connect(envTableModel, &EnvironmentTableModel::stepChanged, [this, envTableModel]()
  {
    CouplingStepCollection csColl(model_->getSteps());
    csColl[indStep_] = envTableModel->getStep();
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
  });

  advGroupBoxLayout->setColumnStretch(1, 1);
  advGroupBoxLayout->setRowStretch(3, 1);
  comTabLayout->setColumnStretch(1, 1);
  comTabLayout->setRowStretch(4, 1);

  connect(ansysTb, &QToolButton::clicked, [this]()
  {
    QPointer<AnsysWizard> wizard{new AnsysWizard(this)};
    wizard->setAttribute(Qt::WA_DeleteOnClose);

    connect(wizard, &QDialog::accepted, [this, wizard]()
    {
      wizard->validateVariables();
      wizard->validateSystems();

      model_->blockNotification("PhysicalModelDefinitionItem");
      wizard->getParser()->populateCouplingStep(model_, indStep_);
      model_->blockNotification();

      item_->update(nullptr, "inputValueChanged");
      item_->update(nullptr, "codeChanged");
      emit updateStepRequested();
    });

    wizard->open();
  });
}

void CouplingStepWidget::setupInputTab(QTabWidget *stepTabWidget)
{
  auto * tab = new QWidget;
  stepTabWidget->addTab(tab, tr("Input"));

  auto * inTabLayout = new QVBoxLayout(tab);
  inTabWidget_ = new DynamicTabWidget;
  inTabLayout->addWidget(inTabWidget_);
  connect(inTabWidget_, &DynamicTabWidget::newTabRequested, [this]()
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingInputFileCollection inColl(cs.getInputFiles());
    inColl.add(CouplingInputFile());
    cs.setInputFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    auto * ciFileWidget = new CouplingInputFileWidget(item_, model_, indStep_, static_cast<int>(inColl.getSize()) - 1);
    inTabWidget_->addTab(ciFileWidget, tr("File"));
    connect(ciFileWidget, &CouplingInputFileWidget::variableListChanged, this, &CouplingStepWidget::variableListChanged);
  });

  connect(inTabWidget_, &DynamicTabWidget::removeTabRequested, [this](int index)
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingInputFileCollection inColl(cs.getInputFiles());
    inColl.erase(inColl.begin() + index);
    cs.setInputFiles(inColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    updateInputFileWidgets(item_);
  });
}

void CouplingStepWidget::setupResourceTab(QTabWidget *stepTabWidget)
{
  auto * tab = new QWidget;
  stepTabWidget->addTab(tab, tr("Resource"));

  auto * resTabLayout = new QGridLayout(tab);
  resourceFileWidget_ = new CouplingResourceFileWidget(model_, indStep_, tab);
  resTabLayout->addWidget(resourceFileWidget_);
  connect(resourceFileWidget_, &CouplingResourceFileWidget::couplingResourceCollectionModified, [this]()
  {
    updateInputFileWidgets(item_);
  });

  updateInputFileWidgets(item_);
}

void CouplingStepWidget::setupOutputTab(QTabWidget *stepTabWidget)
{
  auto * tab = new QWidget;
  stepTabWidget->addTab(tab, tr("Output"));

  auto * outTabLayout = new QGridLayout(tab);
  auto * outTabWidget = new DynamicTabWidget;
  outTabLayout->addWidget(outTabWidget);
  connect(outTabWidget, &DynamicTabWidget::newTabRequested, [this, outTabWidget]()
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingOutputFileCollection outColl(cs.getOutputFiles());
    outColl.add(CouplingOutputFile());
    cs.setOutputFiles(outColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    auto * outFileWidget = new CouplingOutputFileWidget(item_, model_, indStep_, static_cast<int>(outColl.getSize()) - 1);
    outTabWidget->addTab(outFileWidget, tr("File"));
    connect(outFileWidget, &CouplingOutputFileWidget::variableListChanged, this, &CouplingStepWidget::variableListChanged);
  });

  connect(outTabWidget, &DynamicTabWidget::removeTabRequested, [this](int index)
  {
    CouplingStepCollection csColl(model_->getSteps());
    CouplingStep cs(csColl[indStep_]);
    CouplingOutputFileCollection outColl(cs.getOutputFiles());
    outColl.erase(outColl.begin() + index);
    cs.setOutputFiles(outColl);
    csColl[indStep_] = cs;
    model_->blockNotification("PhysicalModelDefinitionItem");
    model_->setSteps(csColl);
    model_->blockNotification();
    item_->update(nullptr, "inputStepChanged");
  });

  auto * cs = new CouplingStep(model_->getSteps()[indStep_]);
  if (cs->getOutputFiles().getSize())
  {
    for (UnsignedInteger i = 0; i < cs->getOutputFiles().getSize(); ++i)
    {
      auto * outFileWidget = new CouplingOutputFileWidget(item_, model_, indStep_, i);
      outTabWidget->addTab(outFileWidget, tr("File"));
    }
  }
  if (outTabWidget->count() < 2)
    outTabWidget->newTabRequested();
  delete cs;
}

void CouplingStepWidget::setupAdditionalProcessingTab(QTabWidget *stepTabWidget)
{
  auto * tab = new QWidget(stepTabWidget);
  stepTabWidget->addTab(tab, tr("Additional processing"));
  auto * pyCodeLayout = new QVBoxLayout(tab);
  auto * pyCodeWidget = new PythonCodeWidget(item_, indStep_, tab);
  pyCodeLayout->addWidget(pyCodeWidget);
}

void CouplingStepWidget::updateInputFileWidgets(PhysicalModelItem *item)
{
  // remove all tabs
  inTabWidget_->clear();

  // fill in the QTabWidget
  CouplingStep cs(model_->getSteps()[indStep_]);
  if (cs.getInputFiles().getSize())
  {
    for (UnsignedInteger i = 0; i < cs.getInputFiles().getSize(); ++i)
    {
      CouplingInputFileWidget * ciFileWidget = new CouplingInputFileWidget(item, model_, indStep_, i);
      inTabWidget_->addTab(ciFileWidget, tr("File"));
    }
  }
  // if no coupling input file : add an empty widget
  if (inTabWidget_->count() < 2)
    inTabWidget_->newTabRequested();

  // update the resource widget
  resourceFileWidget_->updateTable();

  item->update(0, "inputStepChanged");
}

CouplingSummaryWidget::CouplingSummaryWidget(PhysicalModelItem * item)
  : QTabWidget()
  , model_(item->getPhysicalModel())
{
  QVBoxLayout * vbox = new QVBoxLayout;
  QSplitter * verticalSplitter = new QSplitter(Qt::Vertical);

  // Table Inputs -------------------------------------------
  QGroupBox * inputsBox = new QGroupBox(tr("Inputs"));
  QVBoxLayout * inputsLayout = new QVBoxLayout(inputsBox);

  // table view
  inputTableView_ = new CopyableTableView;
  inputTableView_->setEditTriggers(QTableView::AllEditTriggers);

  InputTableModel * inputTableModel = new InputTableModel(model_, inputTableView_);
  inputTableView_->setModel(inputTableModel);

  inputsLayout->addWidget(inputTableView_);
  verticalSplitter->addWidget(inputsBox);
  verticalSplitter->setStretchFactor(0, 5);

  // Table Outputs -------------------------------------------
  QGroupBox * outputsBox = new QGroupBox(tr("Outputs"));
  QVBoxLayout * outputsLayout = new QVBoxLayout(outputsBox);

  // table view
  outputTableView_ = new CopyableTableView;
  outputTableView_->setEditTriggers(QTableView::NoEditTriggers);

  OutputTableModel * outputTableModel = new OutputTableModel(model_, outputTableView_);
  outputTableView_->setModel(outputTableModel);

  // connections
  outputsLayout->addWidget(outputTableView_);
  verticalSplitter->addWidget(outputsBox);
  verticalSplitter->setStretchFactor(1, 3);

  vbox->addWidget(verticalSplitter);


  setLayout(vbox);
}

void CouplingSummaryWidget::showEvent(QShowEvent *event)
{
  QTabWidget::showEvent(event);
  qobject_cast<InputTableModel*>(inputTableView_->model())->updateData();
  qobject_cast<OutputTableModel*>(outputTableView_->model())->updateData();
}

PythonCodeModel::PythonCodeModel(PhysicalModelItem * item, int indStep, QWidget * parent)
  : QAbstractTableModel(parent)
  , model_(item->getPhysicalModel())
  , indStep_(indStep)
{

}

int PythonCodeModel::columnCount(const QModelIndex & /*parent*/) const
{
  return 1;
}


int PythonCodeModel::rowCount(const QModelIndex & /*parent*/) const
{
  return 1;
}


QVariant PythonCodeModel::data(const QModelIndex & index, int role) const
{
  if (!index.isValid())
    return QVariant();

  if (role == Qt::DisplayRole || role == Qt::EditRole)
  {
    CouplingPhysicalModel * model = dynamic_cast<CouplingPhysicalModel*>(model_.getImplementation().get());
    CouplingStep cs = model->getSteps()[indStep_];
    return QString::fromUtf8(cs.getCode().c_str());
  }
  return QVariant();
}


bool PythonCodeModel::setData(const QModelIndex & index, const QVariant & value, int role)
{
  if (!index.isValid())
    return false;

  if (role == Qt::EditRole)
  {
    model_.blockNotification("PhysicalModelDefinitionItem");
    CouplingPhysicalModel * model = dynamic_cast<CouplingPhysicalModel*>(model_.getImplementation().get());
    CouplingStepCollection csColl = model->getSteps();
    csColl[indStep_].setCode(value.toString().toUtf8().data());
    dynamic_cast<CouplingPhysicalModel*>(model_.getImplementation().get())->setSteps(csColl);
    model_.blockNotification();
    emit dataChanged();
    return true;
  }
  return false;
}


Qt::ItemFlags PythonCodeModel::flags(const QModelIndex & index) const
{
  return Qt::ItemIsEditable | QAbstractTableModel::flags(index);
}


void PythonCodeModel::updateData()
{
  beginResetModel();
  endResetModel();
}

PythonCodeWidget::PythonCodeWidget(PhysicalModelItem * item, const int indStep, QWidget *parent)
  : QWidget(parent)
{
  QVBoxLayout * widgetLayout = new QVBoxLayout;
  QTableView * codeView = new QTableView;
  codeView->setEditTriggers(QTableView::AllEditTriggers);
  codeView->horizontalHeader()->setStretchLastSection(true);
  codeView->verticalHeader()->setStretchLastSection(true);
  codeView->horizontalHeader()->hide();
  codeView->verticalHeader()->hide();
  codeView->setItemDelegate(new CodeDelegate(codeView));

  PythonCodeModel * codeModel = new PythonCodeModel(item, indStep, parent);
  codeView->setModel(codeModel);
  codeView->openPersistentEditor(codeModel->index(0, 0));
  connect(item, &PhysicalModelItem::codeChanged, codeModel, &PythonCodeModel::updateData);
  widgetLayout->addWidget(codeView);
  setLayout(widgetLayout);
}
}
