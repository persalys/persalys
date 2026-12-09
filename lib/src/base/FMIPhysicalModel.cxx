//                                               -*- C++ -*-
/**
 *  @brief FMIPhysicalModel implements models defined by an fmu file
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
#include "persalys/FMIPhysicalModel.hxx"
#include "persalys/PythonScriptEvaluation.hxx"
#include "persalys/FMUInfo.hxx"
#include "persalys/BaseTools.hxx"

#include <openturns/PersistentObjectFactory.hxx>
#include <openturns/MemoizeFunction.hxx>

using namespace OT;

namespace PERSALYS
{

CLASSNAMEINIT(FMIPhysicalModel)

static Factory<FMIPhysicalModel> Factory_FMIPhysicalModel;

/* Default constructor */
FMIPhysicalModel::FMIPhysicalModel(const String & name)
  : PythonPhysicalModel(name)
{
}


/* Constructor with parameters */
FMIPhysicalModel::FMIPhysicalModel(const String & name,
                                   const String & fileName,
                                   const String & fmuType)
  : PythonPhysicalModel(name)
{
  setFMUType(fmuType);
  setFMUFileName(fileName);
}


/* Constructor with parameters */
FMIPhysicalModel::FMIPhysicalModel(const String & name,
                                   const InputCollection & inputs,
                                   const OutputCollection & outputs,
                                   const String & fileName,
                                   const String & fmuType)
  : PythonPhysicalModel(name)
{
  PhysicalModelImplementation::setInputs(inputs);
  PhysicalModelImplementation::setOutputs(outputs);

  Description inputNames(getInputNames());
  Description outputNames(getOutputNames());

  setFMUType(fmuType);
  setFMUFileName(fileName);

  reassignVariables(inputNames, outputNames);

  // recopy variable data as they're reset by setCode
  PhysicalModelImplementation::setInputs(inputs);
  PhysicalModelImplementation::setOutputs(outputs);
}


/* Virtual constructor */
FMIPhysicalModel* FMIPhysicalModel::clone() const
{
  return new FMIPhysicalModel(*this);
}


String FMIPhysicalModel::getFMUType() const
{
  return fmuType_;
}

void FMIPhysicalModel::setFMUType(const String & fmuType)
{
  fmuType_ = fmuType;
}

String FMIPhysicalModel::getFMUFileName() const
{
  return fmuFileName_;
}


void FMIPhysicalModel::setFMUFileName(const String & fileName)
{
  setFMUFileName(fileName, FMUInfo(fileName, fmuType_));
}


void FMIPhysicalModel::setFMUFileName(const String & fileName, const FMUInfo & info)
{
  fmuInfo_ = info;
  Description allVars(fmuInfo_.getVariableNames());
  Indices allCausalities(fmuInfo_.getCausality());

  // default IO selection follows the causality codes of the FMU version:
  // FMI 1.0: INPUT(0), OUTPUT(1); FMI 2.0: INPUT(2), OUTPUT(3);
  // FMI 3.0: INPUT(3), OUTPUT(4)
  UnsignedInteger inputCausality = 2;
  UnsignedInteger outputCausality = 3;
  if (fmuInfo_.getFMIVersion() == "3.0")
  {
    inputCausality = 3;
    outputCausality = 4;
  }
  else if (fmuInfo_.getFMIVersion() == "1.0")
  {
    inputCausality = 0;
    outputCausality = 1;
  }

  Description inputVars;
  Description outputVars;
  for (UnsignedInteger i = 0; i < allVars.getSize(); ++ i)
  {
    if (allCausalities[i] == inputCausality)
      inputVars.add(allVars[i]);
    else if (allCausalities[i] == outputCausality)
      outputVars.add(allVars[i]);
  }

  fmuFileName_ = fileName;
  reassignVariables(inputVars, outputVars);

  Description fixedKeys(fmuInfo_.getStartKeys());
  Point fixedValues(fmuInfo_.getStartValues());

  for(UnsignedInteger i = 0; i < fixedKeys.getSize(); ++i)
  {
    if (hasInputNamed(fixedKeys[i]))
      getInputByName(fixedKeys[i]).setValue(fixedValues[i]);
    if (hasOutputNamed(fixedKeys[i]))
      getOutputByName(fixedKeys[i]).setValue(fixedValues[i]);
  }

  notify("fmuChanged");
}


FMUInfo FMIPhysicalModel::getFMUInfo() const
{
  return fmuInfo_;
}


void FMIPhysicalModel::reassignVariables(const Description & inputNames,
    const Description & outputNames)
{
  // replace dots by underscores in variables names
  const Description inputNamesUnderscore = Tools::GetNormalizedVariables(inputNames);
  const Description outputNamesUnderscore = Tools::GetNormalizedVariables(outputNames);

  const String inputNamesUnderscoreStr(Parameters::GetOTDescriptionStr(inputNamesUnderscore, false, false));
  const String outputNamesUnderscoreStr(Parameters::GetOTDescriptionStr(outputNamesUnderscore, false, false));

  OSS code;
  code << "import otfmi\n\n";

  code << "def _exec(" << inputNamesUnderscoreStr << "):\n";
  code << "    path_fmu = r'" << fmuFileName_ << "'\n";
  code << "    inputs = " << Parameters::GetOTDescriptionStr(inputNames) << "\n";
  code << "    outputs = " << Parameters::GetOTDescriptionStr(outputNames) << "\n";
  code << "    kind = " << (fmuType_ == "auto" ? String("None") : "'" + fmuType_ + "'") << "\n";
  // the cached model is keyed on the FMU identity, not just its presence:
  // the worker processes of the parallel pool reuse _exec across batches,
  // so a function object must never keep serving a model built from
  // different parameters
  code << "    fmu_id = (path_fmu, tuple(inputs), tuple(outputs), kind)\n";
  code << "    if getattr(_exec, 'model_fmu_id', None) != fmu_id:\n";
  code << "        _exec.model_fmu = otfmi.OpenTURNSFMUFunction(path_fmu, inputs_fmu=inputs, outputs_fmu=outputs, kind=kind)\n";
  code << "        _exec.model_fmu_id = fmu_id\n";
  code << "    __X = [" << inputNamesUnderscoreStr << "]\n";

  code << "    " << outputNamesUnderscoreStr;
  // Function always returns a sequence
  code << " = _exec.model_fmu(__X)" << (outputNames.getSize() == 1 ? "[0]" : "") << "\n";

  code << "    return " << outputNamesUnderscoreStr << "\n";

  // save full variables because setCode drops renamed variables
  // (distribution, finite-difference step, selection state, ... would be lost)
  std::map<String, Input> inputMap;
  std::map<String, Output> outputMap;
  for(UnsignedInteger i = 0; i < inputNames.getSize(); ++ i)
  {
    const String varName(inputNames[i]);
    if (hasInputNamed(varName))
      inputMap.emplace(varName, getInputByName(varName));
  }
  for(UnsignedInteger i = 0; i < outputNames.getSize(); ++ i)
  {
    const String varName(outputNames[i]);
    if (hasOutputNamed(varName))
      outputMap.emplace(varName, getOutputByName(varName));
  }

  setCode(code);

  // Variable names with dots have changed: restore original names and attributes
  for(UnsignedInteger i = 0; i < inputNames.getSize(); ++ i)
  {
    const String oldName(inputNames[i]);
    const String newName(inputNamesUnderscore[i]);
    if (newName != oldName)
    {
      getInputByName(newName).setName(oldName);
      const auto it = inputMap.find(oldName);
      if (it != inputMap.end())
      {
        const Input & saved = it->second;
        Input & restored = getInputByName(oldName);
        restored.setValue(saved.getValue());
        restored.setDescription(saved.getDescription());
        restored.setUnit(saved.getUnit());
        restored.setFiniteDifferenceStep(saved.getFiniteDifferenceStep());
        restored.setDistributionParametersType(saved.getDistributionParametersType());
        if (saved.isStochastic())
          restored.setDistribution(saved.getDistribution());
        else if (restored.isStochastic())
          restored.setStochastic(false);
      }
    }
  }
  for(UnsignedInteger i = 0; i < outputNames.getSize(); ++ i)
  {
    const String oldName(outputNames[i]);
    const String newName(outputNamesUnderscore[i]);
    if (newName != oldName)
    {
      getOutputByName(newName).setName(oldName);
      const auto it = outputMap.find(oldName);
      if (it != outputMap.end())
      {
        const Output & saved = it->second;
        Output & restored = getOutputByName(oldName);
        restored.setValue(saved.getValue());
        restored.setDescription(saved.getDescription());
        restored.setUnit(saved.getUnit());
        restored.setIsSelected(saved.isSelected());
        restored.setHasBeenComputed(saved.hasBeenComputed());
      }
    }
  }
}

Function FMIPhysicalModel::getFunction() const
{
  if (!getInputDimension())
    throw PhysicalModelNotValidException(HERE) << "The physical model has no inputs.";
  if (!getOutputDimension())
    throw PhysicalModelNotValidException(HERE) << "The physical model has no outputs.";

  PythonScriptEvaluation evaluation(getInputNames(), getOutputNames(), getCode());
  evaluation.setParallel(isParallel());
  Function function = MemoizeFunction(evaluation);
  return function;
}


String FMIPhysicalModel::getHTMLDescription() const
{
  OSS oss;
  oss << PhysicalModelImplementation::getHTMLDescription();
  oss << "<h3>Outputs</h3><p>";
  oss << "<table style=\"width:100%\" border=\"1\" cellpadding=\"5\">";
  oss << "<tr>";
  oss << "  <th>Name</th>";
  oss << "  <th>Description</th>";
  oss << "</tr>";
  for (UnsignedInteger i = 0; i < getOutputDimension(); ++i)
  {
    oss << "<tr>";
    oss << "  <td>" << getOutputNames()[i] << "</td>";
    const String desc(getOutputs()[i].getDescription());
    oss << "  <td>" << (desc.empty() ? "-" : desc) << "</td>";
    oss << "</tr>";
  }
  oss << "</table></p>";
  oss << "<h3>File name</h3>";
  oss << "<section><p>";
  oss << getFMUFileName();
  oss << "</p></section>";

  return oss;
}


String FMIPhysicalModel::getPythonScript() const
{
  OSS oss;

  for (UnsignedInteger i = 0; i < getInputDimension(); ++ i)
    oss << getInputs()[i].getPythonScript();

  for (UnsignedInteger i = 0; i < getOutputDimension(); ++ i)
    oss << getOutputs()[i].getPythonScript();

  oss << "inputs = [";
  for (UnsignedInteger i = 0; i < getInputDimension(); ++ i)
  {
    String inputName(getInputs()[i].getName());
    std::replace(inputName.begin(), inputName.end(), '.', '_');
    oss << inputName;
    if (i < getInputDimension() - 1)
      oss << ", ";
  }
  oss << "]\n";

  oss << "outputs = [";
  for (UnsignedInteger i = 0; i < getOutputDimension(); ++ i)
  {
    String outputName(getOutputs()[i].getName());
    std::replace(outputName.begin(), outputName.end(), '.', '_');
    oss << outputName;
    if (i < getOutputDimension() - 1)
      oss << ", ";
  }
  oss << "]\n";

  oss << "fmuFile = r'" + getFMUFileName() + "'\n";
  oss << "fmuType = '" + getFMUType() + "'\n";
  oss << getName() + " = persalys.FMIPhysicalModel('" + getName() + "', inputs, outputs, fmuFile, fmuType)\n";
  if (isParallel())
    oss << getName() + ".setParallel(True)\n";

  oss << PhysicalModelImplementation::getCopulaPythonScript();

  return oss;
}


/** String converter */
String FMIPhysicalModel::__repr__() const
{
  OSS oss;
  oss << PhysicalModelImplementation::__repr__()
      << " fmuFileName=" << getFMUFileName();
  return oss;
}


/* Method save() stores the object through the StorageManager */
void FMIPhysicalModel::save(Advocate & adv) const
{
  PythonPhysicalModel::save(adv);
  adv.saveAttribute("fmuFileName_", fmuFileName_);
  adv.saveAttribute("fmuType_", fmuType_);
  adv.saveAttribute("fmuInfo_", fmuInfo_);
}


/* Method load() reloads the object from the StorageManager */
void FMIPhysicalModel::load(Advocate & adv)
{
  PythonPhysicalModel::load(adv);
  adv.loadAttribute("fmuFileName_", fmuFileName_);
  if (adv.hasAttribute("fmuType_"))
    adv.loadAttribute("fmuType_", fmuType_);
  adv.loadAttribute("fmuInfo_", fmuInfo_);
}


}
