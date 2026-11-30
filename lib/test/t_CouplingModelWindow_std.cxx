//                                               -*- C++ -*-
/**
 *  @brief Tests for the coupling model window cache editors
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
#include "persalys/CouplingPhysicalModel.hxx"
#include "persalys/PhysicalModelDefinitionItem.hxx"
#include "persalys/CollapsibleGroupBox.hxx"
#include "persalys/PythonEnvironment.hxx"

#include <openturns/OTtestcode.hxx>

#include <QtTest/QtTest>
#include <QLabel>
#include <QLineEdit>

using namespace OT;
using namespace OT::Test;

namespace PERSALYS
{
class TestCouplingModelWindow : public QObject
{
  Q_OBJECT

private:
  CollapsibleGroupBox * findAdvancedGroupBox(CouplingModelWindow & window) const
  {
    const QList<CollapsibleGroupBox *> groupBoxes = window.findChildren<CollapsibleGroupBox *>();
    for (CollapsibleGroupBox * groupBox : groupBoxes)
      if (groupBox->title() == "Advanced parameters")
        return groupBox;
    return nullptr;
  }

  QStringList findLabels(CollapsibleGroupBox * groupBox) const
  {
    QStringList labels;
    const QList<QLabel *> labelWidgets = groupBox->findChildren<QLabel *>();
    for (const QLabel * label : labelWidgets)
      labels << label->text();
    return labels;
  }

  bool setPath(FilePathWidget * filePath, const QString & path) const
  {
    QLineEdit * lineEdit = filePath->findChild<QLineEdit *>();
    if (!lineEdit)
      return false;
    lineEdit->setText(path);
    return QMetaObject::invokeMethod(lineEdit, "editingFinished");
  }

private slots:
  void TestSingleCacheFileEditor() const
  {
    CouplingPhysicalModel model("model");
    model.setCacheFile("cache.csv");

    PhysicalModelDefinitionItem item{PhysicalModel(model)};
    CouplingModelWindow window(&item);
    auto * itemModel = dynamic_cast<CouplingPhysicalModel *>(item.getPhysicalModel().getImplementation().get());
    QVERIFY2(itemModel, "coupling model not found in the item");

    CollapsibleGroupBox * advancedGroupBox = findAdvancedGroupBox(window);
    QVERIFY2(advancedGroupBox, "advanced parameters group box not found");

    const QStringList labels = findLabels(advancedGroupBox);
    QVERIFY2(labels.contains("Cache file"), "single cache label not found");
    QVERIFY2(!labels.contains("Cache input file"), "legacy cache input label found for a single cache model");
    QVERIFY2(!labels.contains("Cache output file"), "legacy cache output label found for a single cache model");

    auto * cachePath = advancedGroupBox->findChild<FilePathWidget *>("cacheFileWidget");
    QVERIFY2(cachePath, "single cache editor not found");
    QVERIFY2(!advancedGroupBox->findChild<FilePathWidget *>("cacheInputFileWidget"), "legacy cache input editor found for a single cache model");
    QVERIFY2(!advancedGroupBox->findChild<FilePathWidget *>("cacheOutputFileWidget"), "legacy cache output editor found for a single cache model");
    QVERIFY2(cachePath->text() == "cache.csv", "wrong single cache path");

    QVERIFY2(setPath(cachePath, "new_cache.csv"), "could not edit the single cache path");
    QVERIFY2(itemModel->getCacheFile() == "new_cache.csv", "single cache path was not updated");
  }
};
}


int main(int argc, char **argv)
{
  TESTPREAMBLE;
  OStream fullprint(std::cout);

  // Python Environment
  PERSALYS::PythonEnvironment env;
  {
    QApplication app(argc, argv);
    PERSALYS::TestCouplingModelWindow tc;
    return QTest::qExec(&tc, argc, argv);
  }
}

#include "t_CouplingModelWindow_std.moc"
