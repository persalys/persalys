#include "persalys/PVSpreadSheetViewWidget.hxx"

#include "persalys/ExportableTableView.hxx"
#include "persalys/SampleTableModel.hxx"
#include "persalys/CustomStandardItemModel.hxx"

#include <pqSpreadSheetViewDecorator.h>
#include <pqSpreadSheetViewModel.h>
#include <pqActiveObjects.h>
#include <pqSpreadSheetView.h>
#include <pqApplicationCore.h>
#include <vtkSMSourceProxy.h>
#include <vtkSMViewProxy.h>
#include <vtkSpreadSheetView.h>
#include <vtkObjectBase.h>
#include <vtkSelection.h>
#include <vtkSelectionNode.h>
#include <vtkIdTypeArray.h>
#include <vtkSMSelectionHelper.h>
#include <vtkSMProxyManager.h>
#include <pqSelectionManager.h>

#include <QMenu>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTableView>
#include <QApplication>
#include <QClipboard>
#include <QItemSelectionModel>
#include <QAction>
#include <QKeySequence>

#include <set>

namespace PERSALYS
{
const char PVSpreadSheetViewWidget::PV_VIEW_TYPE[] = "SpreadSheetView";

const char PVSpreadSheetViewWidget::PV_REPRESENTATION_TYPE[] = "SpreadSheetRepresentation";

PVSpreadSheetViewWidget::PVSpreadSheetViewWidget(QWidget *parent, PVServerManagerInterface *smb)
  : PVViewWidget(parent, smb, PV_VIEW_TYPE)
{
  // context menu
  setContextMenuPolicy(Qt::CustomContextMenu);
  connect(this, &PVSpreadSheetViewWidget::customContextMenuRequested, this, &PVSpreadSheetViewWidget::contextMenu);
}


PVSpreadSheetViewWidget::~PVSpreadSheetViewWidget()
{
}


// show the context menu when right clicking
void PVSpreadSheetViewWidget::contextMenu(const QPoint& pos)
{
  QMenu menu;
  QAction * exportDataAction = menu.addAction(QIcon(":/images/document-export-table.png"), tr("Export"));
  connect(exportDataAction, &QAction::triggered, this, &PVSpreadSheetViewWidget::exportDataRequested);

  QAction * copyDataAction = menu.addAction(QIcon(":/images/document-export.png"), tr("Copy"));
  connect(copyDataAction, &QAction::triggered, this, &PVSpreadSheetViewWidget::copyDataRequested);

  menu.exec(mapToGlobal(pos));
}


void PVSpreadSheetViewWidget::copyToClipboard()
{
  pqSpreadSheetView * view = qobject_cast<pqSpreadSheetView*>(getView());
  if (!view)
    return;
  QTableView * table = view->widget()->findChild<QTableView*>();
  if (!table)
    return;
  QItemSelectionModel * selModel = table->selectionModel();
  if (!selModel || !selModel->hasSelection())
    return;
  QModelIndexList selected = selModel->selectedIndexes();
  if (selected.isEmpty())
    return;
  // visible columns only (skip __vtkIsSelected__, masks, ...)
  // in model order, which follows the ordered column list
  std::set<int> columns;
  std::set<int> rows;
  for (const QModelIndex & idx : selected)
  {
    if (!table->isColumnHidden(idx.column()))
    {
      columns.insert(idx.column());
      rows.insert(idx.row());
    }
  }
  if (columns.empty() || rows.empty())
    return;

  const QAbstractItemModel * model = table->model();
  QString result;
  // header
  bool first = true;
  for (int col : columns)
  {
    if (!first)
      result.append(',');
    first = false;
    result.append(model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString());
  }
  result.append('\n');
  // data, rows sorted, comma separated
  for (int row : rows)
  {
    first = true;
    for (int col : columns)
    {
      if (!first)
        result.append(',');
      first = false;
      result.append(model->data(model->index(row, col)).toString());
    }
    result.append('\n');
  }

  QApplication::clipboard()->setText(result);
}


QWidget * PVSpreadSheetViewWidget::GetSpreadSheetViewWidget(PVSpreadSheetViewWidget *pvWidget, const OT::Sample &sample, Item *item, const OT::Description& errorDesc)
{
  QWidget * mainWidget = new QWidget;
  QVBoxLayout * mainLayout = new QVBoxLayout(mainWidget);

  QHBoxLayout * hLayout = new QHBoxLayout;
  // - sample size
  QLabel * sizeLabel = new QLabel(tr("Size") + " : " + QString::number(sample.getSize()));
  hLayout->addWidget(sizeLabel);
  hLayout->addStretch();
  // - export button
  QPushButton * exportButton = new QPushButton(QIcon(":/images/document-export-table.png"), tr("Export"));
  hLayout->addWidget(exportButton);
  mainLayout->addLayout(hLayout);

  // - table
  ExportableTableView * tableView = new ExportableTableView;
  if(errorDesc.getSize())
  {
    CustomStandardItemModel* tableModel = new CustomStandardItemModel(sample.getSize() + 1, sample.getDimension() + 2, tableView);

    // header
    tableModel->setNotEditableHeaderItem(0, 0, tr("Row ID"));
    for (OT::UnsignedInteger j = 0; j < sample.getDimension(); ++j)
      tableModel->setNotEditableHeaderItem(0, j + 1, sample.getDescription()[j].c_str());
    tableModel->setNotEditableHeaderItem(0, sample.getDimension() + 1,
                                         tr("Error message"));

    // Error Desc
    for (OT::UnsignedInteger i = 0; i < sample.getSize(); ++i)
    {
      tableModel->setNotEditableItem(i + 1, 0, i);
      for (OT::UnsignedInteger j = 0; j < sample.getDimension(); ++j)
        tableModel->setNotEditableItem(i + 1, j + 1, sample[i][j]);
      tableModel->setNotEditableItem(i + 1, sample.getDimension() + 1,
                                     errorDesc[i].c_str());
    }

    tableView->setModel(tableModel);
    pvWidget->setData(sample, errorDesc);
  }
  else
  {
    SampleTableModel * tableModel = new SampleTableModel(sample, tableView);
    tableView->setModel(tableModel);
    pvWidget->setData(sample);
  }

  connect(exportButton, &QPushButton::clicked, tableView, &ExportableTableView::exportData);
  connect(pvWidget, &PVSpreadSheetViewWidget::exportDataRequested, tableView, &ExportableTableView::exportData);

  if (item)
    connect(item, &Item::dataExportRequested, tableView, &ExportableTableView::exportData);
  mainLayout->addWidget(pvWidget);

  // add decorator
  pqSpreadSheetView * view = qobject_cast<pqSpreadSheetView*>(pvWidget->getView());
  if (view)
  {
    view->setParent(pvWidget);
    pqSpreadSheetViewDecorator * decorator = new pqSpreadSheetViewDecorator(view);
    // hide decorator header
    // see header location at: pqSpreadSheetViewDecorator::pqSpreadSheetViewDecorator
    // ParaView-v5.10.1/Qt/ApplicationComponents/pqSpreadSheetViewDecorator.cxx:361
    QVBoxLayout* decoratorLayout = qobject_cast<QVBoxLayout*>(view->widget()->layout());
    if(decoratorLayout)
    {
      decoratorLayout->itemAt(0)->widget()->setVisible(false);
    }
    else
      throw OT::InternalException(HERE) << "Cannot find header layout from PVSpreadSheetViewWidget";

    // preserve original column order instead of alphabetical sorting
    vtkSMViewProxy* viewProxy = view->getViewProxy();
    if (viewProxy)
    {
      vtkObjectBase* clientSideObj = viewProxy->GetClientSideObject();
      vtkSpreadSheetView* ssView = vtkSpreadSheetView::SafeDownCast(clientSideObj);
      if (ssView)
      {
        std::vector<std::string> orderedColumns;
        OT::Description desc = sample.getDescription();
        orderedColumns.reserve(desc.getSize() + (errorDesc.getSize() ? 1 : 0));
        for (OT::UnsignedInteger i = 0; i < desc.getSize(); ++i)
          orderedColumns.push_back(desc[i]);
        if (errorDesc.getSize())
          orderedColumns.push_back(QObject::tr("Error message").toStdString());
        ssView->SetOrderedColumnList(orderedColumns);
        ssView->OrderColumnsByList(true);
      }
    }

    connect(pvWidget, &PVSpreadSheetViewWidget::copyDataRequested, pvWidget, &PVSpreadSheetViewWidget::copyToClipboard);

    // pqSpreadSheetViewDecorator::copyToClipboard() toggles "SelectionOnly"
    // and re-renders the view, causing flicker and scrollbar reset.
    // Use the flicker-free copy above instead and drop its Copy-shortcut filter.
    mainWidget->removeEventFilter(decorator);
    if (QTableView * pvTable = view->widget()->findChild<QTableView*>())
    {
      QAction * copyShortcut = new QAction(pvTable);
      copyShortcut->setShortcut(QKeySequence::Copy);
      copyShortcut->setShortcutContext(Qt::WidgetShortcut);
      QObject::connect(copyShortcut, &QAction::triggered, pvWidget, &PVSpreadSheetViewWidget::copyToClipboard);
      pvTable->addAction(copyShortcut);
    }
  }

  return mainWidget;
}
}
