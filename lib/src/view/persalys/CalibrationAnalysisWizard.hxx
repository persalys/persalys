//                                               -*- C++ -*-
/**
 *  @brief QWizard to define a calibration analysis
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
#ifndef PERSALYS_CALIBRATIONANALYSISWIZARD_HXX
#define PERSALYS_CALIBRATIONANALYSISWIZARD_HXX

#include "persalys/AnalysisWizard.hxx"
#include "persalys/OptimizationWizard.hxx"
#include "persalys/ParametersDefinitionWizard.hxx"
#include "persalys/ExperimentTableModel.hxx"
#include "persalys/OptimizationWizard.hxx"
#include "persalys/CalibrationTableModel.hxx"
#include "persalys/ExportableTableView.hxx"
#include "persalys/ErrorWidget.hxx"

#include <openturns/Interval.hxx>
#include <openturns/OptimizationAlgorithm.hxx>

#include <QComboBox>
#include <QCheckBox>
#include <QWizardPage>
#include <QLabel>
#include <QButtonGroup>
#include <QStandardItemModel>
#include <QTableView>

namespace PERSALYS
{
class PERSALYS_VIEW_API CalibrationIntroPage : public QWizardPage
{
  Q_OBJECT

public:

  enum Algorithm {LinearLeastSquares, NonlinearLeastSquares, LinearGaussian, NonlinearGaussian};

  explicit CalibrationIntroPage(QWidget* parent = nullptr);

  void initialize(const Analysis& analysis, QList<DesignOfExperiment> observationsList);
  DesignOfExperiment getObservations() const;
  int getMethodId() const;

public slots:
  void changeObservationsLabel(int);
signals:
  void methodChanged(int);
  void observationsChanged(const DesignOfExperiment&);

private:
  QComboBox           * observationsComboBox_       = nullptr;
  QStandardItemModel  * observationsComboBoxModel_  = nullptr;
  QLabel              * observationsLabel_          = nullptr;
  QButtonGroup        * methodGroup_                = nullptr;
};


class PERSALYS_VIEW_API CalibrationReferencePointPage : public QWizardPage
{
  Q_OBJECT

  friend class TestCalibrationAnalysisWizard;

public:
  explicit CalibrationReferencePointPage(QWidget* parent = nullptr);

  OT::PointWithDescription getFixedValues() const;
  OT::PointWithDescription getCalibratedInputs() const;
  bool validatePage() override;

public slots:
  void updateData(const PhysicalModel& model);
signals:
  void modelChanged(const PhysicalModel&);

private:
  PhysicalModel model_;
  QLabel                * calibratedLabel_    = nullptr;
  QLabel                * fixedLabel_         = nullptr;
  ExportableTableView   * tableView_          = nullptr;
  CalibrationTableModel * tableModel_         = nullptr;
  ErrorWidget           * errorMessageWidget_ = nullptr;
};


class PERSALYS_VIEW_API CalibrationDistributionPage : public QWizardPage
{
  Q_OBJECT

public:
  CalibrationDistributionPage(const QString& title, const QString& subTitle, QWidget* parent = nullptr);

  OT::Distribution getDistribution() const;

public slots:
  void updateData(const PhysicalModel& model);
signals:
  void updateWidgetRequested();

private:
  PhysicalModel model_;
};


class PERSALYS_VIEW_API CalibrationParametersPage : public QWizardPage
{
  Q_OBJECT

public:
  explicit CalibrationParametersPage(QWidget* parent = nullptr);
  void initialize(const Analysis& analysis);
  void updateAnalysis(CalibrationAnalysis * analysis_ptr);
  void initializePage() override;

protected:
  void buildInterface();
  void updateLabel();

private:
  DoubleSpinBox                 * ciLengthSpinbox_        = nullptr;
  QWidget                       * bootStrapWidget_        = nullptr;
  QCheckBox                     * bootstrapCheckBox_      = nullptr;
  UIntSpinBox                   * bootStrapSizeSpinBox_   = nullptr;
  OptimizationStoppingCriteria  * stoppingCriteriaLayout_ = nullptr;
  QWidget                       * maxEvalWidget_          = nullptr;
  QLabel                        * maxNbEvalLabel_         = nullptr;
};


class PERSALYS_VIEW_API CalibrationBoundsTableModel : public QAbstractTableModel
{
  Q_OBJECT

public:
  explicit CalibrationBoundsTableModel(QObject *parent = nullptr);

  void updateData(const OT::PointWithDescription & calibratedInputs, const OT::Interval & bounds);
  OT::Interval getBounds() const;

  int columnCount(const QModelIndex & parent = QModelIndex()) const override;
  int rowCount(const QModelIndex & parent = QModelIndex()) const override;
  QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
  QVariant data(const QModelIndex & index, int role = Qt::DisplayRole) const override;
  bool setData(const QModelIndex & index, const QVariant & value, int role) override;
  Qt::ItemFlags flags(const QModelIndex & index) const override;

signals:
  void boundsChanged(const OT::Interval & bounds);

private:
  OT::Description names_;
  OT::Point startingPoint_;
  OT::Interval bounds_;
};


class PERSALYS_VIEW_API CalibrationBoundsPage : public QWizardPage
{
  Q_OBJECT

  friend class TestCalibrationAnalysisWizard;

public:
  explicit CalibrationBoundsPage(QWidget* parent = nullptr);

  void updateData(const OT::PointWithDescription & calibratedInputs, const OT::Interval & bounds);
  OT::Interval getBounds() const;
  bool validatePage() override;

signals:
  void boundsChanged(const OT::Interval & bounds);

private:
  ExportableTableView         * tableView_   = nullptr;
  CalibrationBoundsTableModel * tableModel_  = nullptr;
  ErrorWidget                 * errorWidget_ = nullptr;
};


class PERSALYS_VIEW_API CalibrationAlgoPage : public QWizardPage
{
  Q_OBJECT

  friend class TestCalibrationAnalysisWizard;

public:
  explicit CalibrationAlgoPage(QWidget* parent = nullptr);

  void buildInterface();
  void initialize(const OT::UnsignedInteger dim, const OT::Interval & bounds, const OT::OptimizationAlgorithm & currentAlgo);
  OT::String getSolverName() const;
  bool validatePage() override;

protected slots:
  void updateRadioButtonsAlgoTable(QModelIndex);
  void openDoc(QModelIndex);

private:
  OT::Description solverNames_;
  QTableView * algoTableView_ = nullptr;
  CustomStandardItemModel * algoTableModel_ = nullptr;
  ErrorWidget * errorWidget_ = nullptr;
};


class PERSALYS_VIEW_API CalibrationAnalysisWizard : public AnalysisWizard
{
  Q_OBJECT

  friend class TestCalibrationAnalysisWizard;

public:
  enum {Page_Intro, Page_RefPoint, Page_PriorDist, Page_ObsErrorDist, Page_Bounds, Page_Algo, Page_Param};

  explicit CalibrationAnalysisWizard(const Analysis& analysis, const bool isGeneralWizard = false, QWidget* parent = nullptr);

  Analysis getAnalysis() const override;
  int nextId() const override;

protected:
  void buildInterface();
  bool isNonLinear() const;

public slots:
  void updatePages(const DesignOfExperiment&);
  void initializePages();
  void updateBoundsPage();
  void updateAlgoPage();
  void fitContent(int);

private:
  QList<DesignOfExperiment>     observationsList_;
  CalibrationIntroPage          * introPage_        = nullptr;
  CalibrationReferencePointPage * refPointPage_     = nullptr;
  CalibrationDistributionPage   * priorDistPage_    = nullptr;
  CalibrationDistributionPage   * obsErrorDistPage_ = nullptr;
  CalibrationBoundsPage         * boundsPage_       = nullptr;
  CalibrationAlgoPage           * algoPage_         = nullptr;
  CalibrationParametersPage     * paramPage_        = nullptr;
  QSize defaultSize_;
};
}
#endif
