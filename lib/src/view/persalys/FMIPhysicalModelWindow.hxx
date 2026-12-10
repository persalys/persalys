//                                               -*- C++ -*-
/**
 *  @brief QMdiSubWindow to define a FMI physical model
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
#ifndef PERSALYS_FMIPHYSICALMODELWINDOW_HXX
#define PERSALYS_FMIPHYSICALMODELWINDOW_HXX

#include "persalys/SubWindow.hxx"
#include "persalys/PhysicalModelItem.hxx"
#include "persalys/CopyableTableView.hxx"
#include "persalys/ListWidgetWithCheckBox.hxx"
#include "persalys/FMUInfo.hxx"
#include "persalys/FMIPhysicalModel.hxx"
#include "persalys/ErrorWidget.hxx"

#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QAbstractTableModel>
#include <QSortFilterProxyModel>
#include <QItemDelegate>
#include <QStandardItemModel>
#include <QTextEdit>
#include <QTreeView>
#include <QMouseEvent>

#include <unordered_map>

namespace PERSALYS
{


class PERSALYS_VIEW_API DataTableModel : public QAbstractTableModel
{
  Q_OBJECT

public:
  explicit DataTableModel(const PhysicalModel & physicalModel, QObject *parent = nullptr);

  int columnCount(const QModelIndex & parent = QModelIndex()) const override;
  int rowCount(const QModelIndex & parent = QModelIndex()) const override;
  QVariant data(const QModelIndex & index, int role) const override;
  bool setData(const QModelIndex & index, const QVariant & value, int role) override;
  Qt::ItemFlags flags(const QModelIndex & index) const override;
  QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

  bool isValid();
  void loadData(const FMUInfo & info);

  OT::Description getVariableNames() const;
  OT::Indices getIO() const;
  OT::Description getProperties() const;
  // causality codes depend on the FMI version, see otfmi:
  // 1.0: INPUT(0), OUTPUT(1), INTERNAL(2), NONE(3), UNKNOWN(4)
  // 2.0: PARAMETER(0), CALCULATED_PARAMETER(1), INPUT(2), OUTPUT(3), LOCAL(4), INDEPENDENT(5), UNKNOWN(6)
  // 3.0: STRUCTURAL_PARAMETER(0), PARAMETER(1), CALCULATED_PARAMETER(2), INPUT(3), OUTPUT(4), LOCAL(5), INDEPENDENT(6), UNKNOWN(7)
  OT::String getFMIVersion() const;
  OT::UnsignedInteger getInputCausality() const;
  OT::UnsignedInteger getOutputCausality() const;
  // otfmi accepts inputs with input/parameter causality
  // and outputs with output/local causality; -1 means no such causality (FMI 1.0)
  int getParameterCausality() const;
  int getLocalCausality() const;
  QString getCausalityName(const int causality) const;
  QStringList getCausalityNames() const;
public slots:
  void updateOutputValues();

signals:
  void errorMessageChanged(QString);
  void ioCountChanged();

private:
  OT::Description filterIOVariables(const OT::UnsignedInteger io) const;
  OT::Description getInputVariableNames() const;
  OT::Description getOutputVariableNames() const;

  PhysicalModel physicalModel_;
  OT::Description properties_;
  OT::Description variableNames_;
  OT::Description descriptions_;
  OT::Indices variability_;
  OT::Indices causality_;
  OT::Indices inputOutput_;//0:none; 1:input; 2:output

  OT::String fmiVersion_ = "2.0";
  OT::Description startKeys_;
  OT::Point startValues_;
  // O(1) lookup of FMU start values: the linear scan of startKeys_
  // inside data() made each cell access O(N)
  std::unordered_map<std::string, double> startValuesMap_;
  // Cached display values: data() must not touch the physical model
  // (getInput/OutputByName scans are O(nIO) per cell)
  OT::Point values_;
  // Row index by variable name for O(nIO) resync of output values
  std::unordered_map<std::string, OT::UnsignedInteger> rowByName_;
};



class PERSALYS_VIEW_API EnumDelegate : public QItemDelegate
{
  Q_OBJECT
public:
  explicit EnumDelegate(const QStringList & enumLabels, QObject *parent = nullptr)
    : QItemDelegate(parent)
    , enumLabels_(enumLabels)
  {
  }

  void setFMIVersion(const QString & version)
  {
    fmiVersion_ = version;
  }

  QWidget *createEditor(QWidget * parent, const QStyleOptionViewItem & /*option*/, const QModelIndex & index) const override
  {
    QComboBox * editor = new QComboBox(parent);
    editor->addItems(enumLabels_);
    QModelIndex causalityIndex = index.sibling(index.row(), 3);
    int causality = index.model()->data(causalityIndex, Qt::EditRole).toInt();
    {
      QStandardItemModel * model = qobject_cast<QStandardItemModel *>(editor->model());
      if (model)
        applyCausalityRules(model, causality);
    }
    return editor;
  }


  void setEditorData(QWidget * editor, const QModelIndex & index) const override
  {
    QComboBox * comboBox = static_cast<QComboBox*>(editor);
    int value = index.model()->data(index, Qt::EditRole).toInt();
    comboBox->setCurrentIndex(value);
    comboBox->setEnabled(comboBox->currentIndex() >= 0);
    QModelIndex causalityIndex = index.sibling(index.row(), 3);
    int causality = index.model()->data(causalityIndex, Qt::EditRole).toInt();
    {
      QStandardItemModel * model = qobject_cast<QStandardItemModel *>(comboBox->model());
      if (model)
        applyCausalityRules(model, causality);
    }
  }


  void setModelData(QWidget * editor, QAbstractItemModel * model, const QModelIndex & index) const override
  {
    QComboBox * comboBox = static_cast<QComboBox*>(editor);
    if (!model->setData(index, QString::number(comboBox->currentIndex()), Qt::EditRole))
    {
      int value = model->data(index, Qt::EditRole).toInt();
      comboBox->setCurrentIndex(value);
    }
  }

 private:
  // mirrors DataTableModel::setData I/O rules (otfmi: inputs accept
  // input/parameter causality, outputs accept output/local causality);
  // item 0=Disabled, 1=Input, 2=Output
  void applyCausalityRules(QStandardItemModel * model, const int causality) const
  {
    const bool is30 = (fmiVersion_ == "3.0");
    const bool is10 = (fmiVersion_ == "1.0");
    const int inputC = is30 ? 3 : (is10 ? 0 : 2);
    const int outputC = is30 ? 4 : (is10 ? 1 : 3);
    const int parameterC = is30 ? 1 : (is10 ? -1 : 0);
    const int localC = is30 ? 5 : (is10 ? -1 : 4);
    // Disabled is always allowed (otfmi accepts any subset of variables)
    // cannot turn into an input: only input/parameter causality allowed
    const bool noInput = (causality != inputC) && (causality != parameterC);
    if (noInput && model->item(1))
      model->item(1)->setEnabled(false); // Input
    // cannot turn into an output: only output/local causality allowed
    const bool noOutput = (causality != outputC) && (causality != localC);
    if (noOutput && model->item(2))
      model->item(2)->setEnabled(false); // Output
  }

  QStringList enumLabels_;
  QString fmiVersion_ = "2.0";
};


class DataFilterProxyModel : public QSortFilterProxyModel
{
  Q_OBJECT

public:
  explicit DataFilterProxyModel(QObject *parent = nullptr);

  void setVariabilityFilter(const QList<int> & variabilityFilter);
  void setCausalityFilter(const QList<int> & causalityFilter);
  void setIOFilter(const QList<int> & ioFilter);
protected:
  bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
  QList<int> variabilityFilter_;
  QList<int> causalityFilter_;
  QList<int> ioFilter_;
};



class TreeItem
{
public:
  explicit TreeItem(const QList<QVariant> &data, TreeItem *parentItem = nullptr);
  ~TreeItem();

  void appendChild(TreeItem *child);

  TreeItem *child(int row);
  void setChild(int row, TreeItem * child);
  void clearChildren();
  int childCount() const;
  int columnCount() const;
  QVariant data(int column) const;
  void setData(const QList<QVariant> &data);
  int row() const;
  TreeItem *parentItem();
  void setParentItem(TreeItem *parentItem);

private:
  QList<TreeItem*> m_childItems;
  QList<QVariant> m_itemData;
  TreeItem *m_parentItem = nullptr;
};


class TreeModel : public QAbstractItemModel
{
  Q_OBJECT

public:
  explicit TreeModel(const QString &data, QObject *parent = nullptr);
  ~TreeModel() override;

  QVariant data(const QModelIndex &index, int role) const override;
  Qt::ItemFlags flags(const QModelIndex &index) const override;
  QVariant headerData(int section, Qt::Orientation orientation,
                      int role = Qt::DisplayRole) const override;
  QModelIndex index(int row, int column,
                    const QModelIndex &parent = QModelIndex()) const override;
  QModelIndex parent(const QModelIndex &index) const override;
  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;

  void setVariableNames(const OT::Description & variableNames);
private:
  void setupModelData(const OT::Description & variableNames);
  static void MergeNodes(TreeItem * node);

  TreeItem *rootItem_ = nullptr;
};



class DeselectableTreeView : public QTreeView
{
public:
  explicit DeselectableTreeView(QWidget *parent = nullptr)
    : QTreeView(parent)
  {
    // style sheet
    const QString styleSheet = " QTreeView::item:selected { background-color: #a5d3a1;\
                                                            color: doubledarkgray;\
                                 }\
                                 QTreeView::branch:selected { background-color: #a5d3a1;\
                                 }\
                                 QTreeView::branch:has-children:!has-siblings:closed,\
                                 QTreeView::branch:closed:has-children:has-siblings { border-image: none;\
                                                                                      image: url(:/images/branch-closed.png);\
                                 }\
                                 QTreeView::branch:open:has-children:!has-siblings,\
                                 QTreeView::branch:open:has-children:has-siblings { border-image: none;\
                                                                                    image: url(:/images/branch-opened.png);\
                                 }\
                                 QTreeView::branch:has-siblings:adjoins-item { border-image: url(:/images/branch-more.png) 0;\
                                 }\
                                 QTreeView::branch:!has-children:!has-siblings:adjoins-item { border-image: url(:/images/branch-end.png) 0;\
                                 }\
                               ";

    setStyleSheet(styleSheet);
  }

private:
  void mousePressEvent(QMouseEvent *event) override
  {
    const QModelIndex item = indexAt(event->pos());
    const bool selected = item.isValid() && selectionModel()->isSelected(item);
    QTreeView::mousePressEvent(event);

    if (!item.isValid() || selected)
    {
      clearSelection();
      selectionModel()->setCurrentIndex(QModelIndex(), QItemSelectionModel::Select);
    }
  }
};



class PERSALYS_VIEW_API FMIPhysicalModelWindow : public SubWindow
{
  Q_OBJECT

public :
  explicit FMIPhysicalModelWindow(PhysicalModelItem * item, QWidget *parent = nullptr);

public slots:
  void selectImportFileDialogRequested();
  void loadModel(const FMUInfo & info);
  void updateFilters();
  void clearFilters();
  void updateIOCount();
  void treeSelect(const QModelIndex & current, const QModelIndex & previous);
  void updateVariablesTableModel();
  void evaluateOutputs();

private:
  FMIPhysicalModel * getFMIPhysicalModel() const;

  PhysicalModel physicalModel_;
  QLineEdit * FMUfileNameEdit_ = nullptr;
  QComboBox * FMUTypeCombobox_ = nullptr;
  QLineEdit * filterTextEdit_ = nullptr;
  QCheckBox * matchCaseCheckBox_ = nullptr;
  QComboBox * searchFieldComboBox_ = nullptr;
  ListWidgetWithCheckBox * variabilityField_ = nullptr;
  ListWidgetWithCheckBox * causalityField_ = nullptr;
  ListWidgetWithCheckBox * ioField_ = nullptr;
  QCheckBox * filterCausalityComboBox_[7] = {};
  CopyableTableView * variablesTableView_ = nullptr;
  DataTableModel * variablesTableModel_ = nullptr;
  EnumDelegate * ioDelegate_ = nullptr;
  DataFilterProxyModel * proxyModel_ = nullptr;
  TreeModel *tree_model_ = nullptr;
  QTableView * propertiesTable_ = nullptr;
  QLabel * ioCountLabel_ = nullptr;
  QLabel * timeInfoLabel_ = nullptr;
  QTabWidget * tabWidget_ = nullptr;

  CopyableTableView * differentiationTableView_ = nullptr;
  ErrorWidget * errorWidget_ = nullptr;
};
}
#endif
