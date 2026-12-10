//                                               -*- C++ -*-
/**
 *  @brief Class to define functional chaos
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
#include "persalys/MetaModelAnalysis.hxx"

#include "persalys/MetaModel.hxx"
#include "persalys/DesignOfExperimentEvaluation.hxx"
#include "persalys/BaseTools.hxx"
#include "persalys/Study.hxx"

#include <openturns/KPermutationsDistribution.hxx>
#include <openturns/RandomGenerator.hxx>
#include <openturns/AggregatedFunction.hxx>
#include <openturns/MetaModelValidation.hxx>

using namespace OT;

namespace PERSALYS
{

/* Default constructor */
MetaModelAnalysis::MetaModelAnalysis()
  : DesignOfExperimentAnalysis()
  , seedTestSample_(ResourceMap::GetAsUnsignedInteger("RandomGenerator-InitialSeed"))
  , seedKFold_(ResourceMap::GetAsUnsignedInteger("RandomGenerator-InitialSeed"))
{
}

/* Constructor with parameters */
MetaModelAnalysis::MetaModelAnalysis(const String& name, const DesignOfExperiment& designOfExperiment)
  : DesignOfExperimentAnalysis(name, designOfExperiment)
  , seedTestSample_(ResourceMap::GetAsUnsignedInteger("RandomGenerator-InitialSeed"))
  , seedKFold_(ResourceMap::GetAsUnsignedInteger("RandomGenerator-InitialSeed"))
{
  if (designOfExperiment_.getOutputSample().getSize())
    setInterestVariables(designOfExperiment_.getOutputSample().getDescription());
}

PythonPhysicalModel MetaModelAnalysis::asPythonPhysicalModel(const Study &study) const
{
  if (hasMoreThanOneObjectWithName(Study::GetInstances(), study.getName()))
    throw DuplicateItemException(HERE, DuplicateItemException::ItemType::Study) << "Two or more studies are opened with the same name";
  
  if (hasMoreThanOneObjectWithName(study.getAnalyses(), getName()))
    throw DuplicateItemException(HERE, DuplicateItemException::ItemType::Analysis) << "There are more than one analysis in the study with name " << getName();

  if (!study.hasAnalysisNamed(getName()))
    throw InvalidArgumentException(HERE) << "There is no analysis named " << getName()<< " in the study " << study.getName();

  PhysicalModel metaModel = getMetaModel();

  const String inputNamesString(Parameters::GetOTDescriptionStr(metaModel.getInputNames(), false, false));
  const String outputNamesString(Parameters::GetOTDescriptionStr(metaModel.getOutputNames(), false, false));

  OSS code;
  code << "import persalys\n";
  code << "\n";
  code << "study = persalys.Study.GetInstanceByName('" << study.getName() << "')\n";
  code << "analysis = study.getAnalysisByName('" << getName() << "').getImplementation()\n";
  code << "metamodel_function = analysis.getResult().getMetaModel().getFunction()\n";
  code << "\n";
  code << "def _exec(" << inputNamesString  << "):\n";
  code << "    " << outputNamesString  << " = metamodel_function([" << inputNamesString << "])";
  if (metaModel.getOutputDimension() <= 1u)
    code << "[0]";          // metamodel_function returns a Point so in dimension 1 we need to extract the value
  code << "\n";
  code << "    return " << outputNamesString << "\n";

  return PythonPhysicalModel(getName(), metaModel.getInputs(), metaModel.getOutputs(), code.str());
}

bool MetaModelAnalysis::analyticalValidation() const
{
  return analyticalValidation_;
}


void MetaModelAnalysis::setAnalyticalValidation(const bool validation)
{
  analyticalValidation_ = validation;
}


bool MetaModelAnalysis::testSampleValidation() const
{
  return testSampleValidation_;
}


void MetaModelAnalysis::setTestSampleValidation(const bool validation)
{
  testSampleValidation_ = validation;
}


bool MetaModelAnalysis::kFoldValidation() const
{
  return kFoldValidation_;
}


void MetaModelAnalysis::setKFoldValidation(const bool validation)
{
  kFoldValidation_ = validation;
}


bool MetaModelAnalysis::leaveOneOutValidation() const
{
  return leaveOneOutValidation_;
}


void MetaModelAnalysis::setLeaveOneOutValidation(const bool validation)
{
  leaveOneOutValidation_ = validation;
}


void MetaModelAnalysis::setTestSampleValidationPercentageOfPoints(const UnsignedInteger percentage)
{
  if (percentage == 0 || percentage >= 100)
    throw InvalidArgumentException(HERE) << "The percentage must be greater than 0 and less than 100";
  percentageTestSample_ = percentage;
}


void MetaModelAnalysis::setTestSampleValidationSeed(const UnsignedInteger seed)
{
  seedTestSample_ = seed;
}


PointWithDescription MetaModelAnalysis::getTestSampleValidationParameters() const
{
  PointWithDescription resu(2);
  resu[0] = percentageTestSample_;
  resu[1] = seedTestSample_;
  Description resuDescription(2);
  resuDescription[0] = "Percentage";
  resuDescription[1] = "Seed";
  resu.setDescription(resuDescription);
  return resu;
}


UnsignedInteger MetaModelAnalysis::getTestSampleValidationPercentageOfPoints() const
{
  return percentageTestSample_;
}


UnsignedInteger MetaModelAnalysis::getTestSampleValidationSeed() const
{
  return seedTestSample_;
}


void MetaModelAnalysis::setKFoldValidationNumberOfFolds(const UnsignedInteger nbFolds)
{
  if (nbFolds < 2)
    throw InvalidArgumentException(HERE) << "The number of folds must be greater than 1 ";
  nbFolds_ = nbFolds;
}


void MetaModelAnalysis::setKFoldValidationSeed(const UnsignedInteger seed)
{
  seedKFold_ = seed;
}


PointWithDescription MetaModelAnalysis::getKFoldValidationParameters() const
{
  PointWithDescription resu(2);
  resu[0] = nbFolds_;
  resu[1] = seedKFold_;
  Description resuDescription(2);
  resuDescription[0] = "Number of folds";
  resuDescription[1] = "Seed";
  resu.setDescription(resuDescription);
  return resu;
}


UnsignedInteger MetaModelAnalysis::getKFoldValidationNumberOfFolds() const
{
  return nbFolds_;
}


UnsignedInteger MetaModelAnalysis::getKFoldValidationSeed() const
{
  return seedKFold_;
}


Sample MetaModelAnalysis::getEffectiveInputSample() const
{
  return designOfExperiment_.getInputSample().getMarginal(designOfExperiment_.getEffectiveInputIndices());
}


Sample MetaModelAnalysis::getEffectiveOutputSample() const
{
  if (!getInterestVariables().getSize())
    throw InvalidDimensionException(HERE) << "You have not defined output variable to be analysed. Set the list of interest variables.";
  if (!designOfExperiment_.getOutputSample().getSize())
    throw InvalidValueException(HERE) << "The output sample is empty. Evaluate the design of experiments.\n";

  const Description modelOutputsNames(designOfExperiment_.getOutputSample().getDescription());
  Indices outputIndices;
  for (UnsignedInteger i = 0; i < getInterestVariables().getSize(); ++i)
  {
    bool outputFound = false;
    for (UnsignedInteger j = 0; j < modelOutputsNames.getSize(); ++j)
    {
      if (modelOutputsNames[j] == getInterestVariables()[i])
      {
        outputIndices.add(j);
        outputFound = true;
        break;
      }
    }
    if (!outputFound)
      throw InvalidArgumentException(HERE) << "The output to analyze "  << getInterestVariables()[i]
                                           << " is not an output of the model " << modelOutputsNames
                                           << ". Check the list of interest variables.";
  }

  Sample effectiveOutputSample(designOfExperiment_.getOutputSample().getMarginal(outputIndices));
  effectiveOutputSample.setDescription(getInterestVariables());

  return effectiveOutputSample;
}


void MetaModelAnalysis::buildMetaModel(MetaModelAnalysisResult& result, const Function& function) const
{
  MetaModel metaModel(getName(), function);

  const Description inputsNames(function.getInputDescription());
  const Description outputsNames(function.getOutputDescription());

  if (designOfExperiment_.hasPhysicalModel())
  {

    const PhysicalModel physicalModel = designOfExperiment_.getPhysicalModel();
    // inputs
    for(UnsignedInteger i = 0; i < inputsNames.getSize(); ++i)
    {
      if (physicalModel.hasInputNamed(inputsNames[i]))
        metaModel.addInput(physicalModel.getInputByName(inputsNames[i]));
      else
        throw InvalidArgumentException(HERE) << "The input " << inputsNames[i] << " of the metamodel is not an input of the physical model.";
    }

    //outputs
    for(UnsignedInteger i = 0; i < outputsNames.getSize(); ++i)
    {
      if (physicalModel.hasOutputNamed(outputsNames[i]))
      {
        Output output(designOfExperiment_.getPhysicalModel().getOutputByName(outputsNames[i]));
        output.setDescription(output.getDescription() + " - Meta model generated by " + getName());
        output.setValue(0.);
        output.setHasBeenComputed(false);
        metaModel.addOutput(output);
      }
      else
        throw InvalidArgumentException(HERE) << "The output " << outputsNames[i] << " of the metamodel is not an output of the physical model.";
    }

    // copula
    metaModel.setBlockIndependentCopula(BlockIndependentCopula(physicalModel.getCopulaCollection()));
  }
  else
  {
    // inputs
    for(UnsignedInteger i = 0; i < inputsNames.getSize(); ++i)
      metaModel.addInput(Input(inputsNames[i]));
    
    // outputs
    for(UnsignedInteger i = 0; i < outputsNames.getSize(); ++i)
      metaModel.addOutput(Output(outputsNames[i]));
    
    if (isDistributionComputed_ && distribution_.getDimension() == inputsNames.getSize())
    {
      for (UnsignedInteger i = 0; i < inputsNames.getSize(); ++i)
      {
        const Distribution marginal = distribution_.getMarginal(i);
        const String inputName = inputsNames[i];
        metaModel.setDistribution(inputName, marginal);
        metaModel.getInputByName(inputName).setValue(marginal.getMean().at(0));
      }

      metaModel.addCopula(inputsNames, distribution_.getCopula());
    }
  }

 result.metaModel_ = metaModel;
}


Function MetaModelAnalysis::runAlgo(const OT::Sample& inputSample, const OT::Sample & outputSample)
{
  const UnsignedInteger outputDimension = outputSample.getDimension();
  Collection<Function> coll(outputDimension);
  for (UnsignedInteger i = 0; i < outputDimension; ++ i)
  {
    coll[i] = runAlgoMarginal(inputSample, outputSample.getMarginal(i));
  }
  return AggregatedFunction(coll);
}

Function MetaModelAnalysis::runAlgoMarginal(const OT::Sample& /*inputSample*/, const OT::Sample & /*outputSample*/)
{
  throw NotYetImplementedException(HERE) << "MetaModelAnalysis::runAlgoMarginal";
}

void MetaModelAnalysis::computeError(const Sample& metaOutSample, const Sample& outSample, Point& mse, Point& q2)
{
  const MetaModelValidation validation(outSample, metaOutSample);
  mse = validation.computeMeanSquaredError();
  q2 = validation.computeR2Score();
}


void MetaModelAnalysis::validateMetaModelResult(MetaModelAnalysisResult& result, const Sample& inputSample)
{
  computeError(result.outputSample_, result.metaModelOutputSample_, result.mse_, result.r2_); 

  // check
  if (analyticalValidation_ || testSampleValidation_ || kFoldValidation_ || leaveOneOutValidation_)
  {
    if (!result.outputSample_.getSize())
      throw InvalidValueException(HERE) << "Problem during the validation of the metamodel: The outputSample is empty.\n";
  }
  else // no validation requested
    return;

  // Partition the data once for all validation methods
  Sample learningInputSample(inputSample);
  Sample learningOutputSample(result.outputSample_);
  Sample testInputSample;
  Sample testOutputSample;
  if (testSampleValidation_)
    splitSamplesForTestValidation(inputSample,
                                  result.outputSample_,
                                  learningInputSample,
                                  learningOutputSample,
                                  testInputSample,
                                  testOutputSample);

  // validation: Analytical
  if (analyticalValidation_)
  {
    try
    {
      computeAnalyticalValidation(result, learningInputSample);
    }
    catch (const std::exception & ex)
    {
      warningMessage_ += OSS() << "Analytical validation failed: " << ex.what() << "\n";
    }
  }

  // validation: Test sample
  if (testSampleValidation_)
  {
    try
    {
      computeTestSampleValidation(result,
                                  learningInputSample,
                                  learningOutputSample,
                                  testInputSample,
                                  testOutputSample);
    }
    catch (const std::exception & ex)
    {
      warningMessage_ += OSS() << "Test sample validation failed: " << ex.what() << "\n";
    }
  }

  // validation: K-Fold
  if (kFoldValidation_)
  {
    try
    {
      computeKFoldValidation(result, learningInputSample, learningOutputSample);
    }
    catch (const std::exception & ex)
    {
      warningMessage_ += OSS() << "K-Fold validation failed: " << ex.what() << "\n";
    }
  }

  // validation: Leave-one-out
  if (leaveOneOutValidation_)
  {
    try
    {
      computeLOOValidation(result, learningInputSample, learningOutputSample);
    }
    catch (const std::exception & ex)
    {
      warningMessage_ += OSS() << "Leave-one-out validation failed: " << ex.what() << "\n";
    }
  }
}


void MetaModelAnalysis::computeAnalyticalValidation(MetaModelAnalysisResult& /*result*/, const Sample& /*inputSample*/)
{
  throw NotYetImplementedException(HERE) << "Analytical validation not available";
}


void MetaModelAnalysis::splitSamplesForTestValidation(const Sample& inputSample,
                                                     const Sample& outputSample,
                                                     Sample& learningInputSample,
                                                     Sample& learningOutputSample,
                                                     Sample& testInputSample,
                                                     Sample& testOutputSample) const
{
  if (inputSample.getSize() != outputSample.getSize())
    throw InvalidArgumentException(HERE) << "The input and output samples must have the same size";

  const UnsignedInteger nbPoints = inputSample.getSize();
  if (nbPoints == 0)
    throw InvalidArgumentException(HERE) << "The sample must not be empty";

  // test sample size
  const UnsignedInteger testSampleSize = (nbPoints * percentageTestSample_ / 100 > 0 ? nbPoints * percentageTestSample_ / 100 : 1);

  // take randomly testSampleSize points in the DOE to use them for the validation
  RandomGenerator::SetSeed(seedTestSample_);
  const Point indicesTestSampleScalar(KPermutationsDistribution(testSampleSize, nbPoints).getRealization());

  Indices indicesTestSample(testSampleSize);
  for(UnsignedInteger i = 0 ; i < testSampleSize ; ++i)
    indicesTestSample[i] = static_cast<UnsignedInteger>(indicesTestSampleScalar[i]);
  std::sort(indicesTestSample.begin(), indicesTestSample.end());
  
  const Indices indicesLearningSample = indicesTestSample.complement(nbPoints);
  
  testInputSample       = inputSample.select(indicesTestSample);
  testOutputSample      = outputSample.select(indicesTestSample);
  learningInputSample   = inputSample.select(indicesLearningSample);
  learningOutputSample  = outputSample.select(indicesLearningSample);
}


void MetaModelAnalysis::computeTestSampleValidation(MetaModelAnalysisResult& result,
                                                   const Sample& learningInputSample,
                                                   const Sample& learningOutputSample,
                                                   const Sample& testInputSample,
                                                   const Sample& testOutputSample)
{
  if (stopRequested_)
  {
    testSampleValidation_ = false;
    return;
  }
  informationMessage_ = "The Test sample validation is running.";
  notifyMessageUpdated();

  // build and run MetaModel Algorithm
  const Function function(runAlgo(learningInputSample, learningOutputSample));

  // fill result
  result.testSampleValidation_.outputSample_ = testOutputSample;
  result.testSampleValidation_.metaModelSample_ = function(testInputSample);
  result.testSampleValidation_.parameters_ = getTestSampleValidationParameters();

  // compute Q2
  computeError(result.testSampleValidation_.metaModelSample_, testOutputSample, result.testSampleValidation_.mse_, result.testSampleValidation_.q2_);
}


void MetaModelAnalysis::computeKFoldValidation(MetaModelAnalysisResult& result,
                                               const Sample& learningInputSample,
                                               const Sample& learningOutputSample)
{
  if (stopRequested_)
  {
    kFoldValidation_ = false;
    return;
  }
  informationMessage_ = "The K-Fold validation is running.";
  notifyMessageUpdated();

  // dimensions
  const UnsignedInteger nbPoints = learningInputSample.getSize();
  const UnsignedInteger outDim = learningOutputSample.getDimension();

  // initialize result
  Sample metaModelSample(nbPoints, outDim);
  Point residuals(outDim);
  Point q2(outDim);

  // we mix the samples points
  RandomGenerator::SetSeed(seedKFold_);
  const Point indices(KPermutationsDistribution(nbPoints, nbPoints).getRealization());
  Sample shuffledInSample(nbPoints, learningInputSample.getDimension());
  Sample shuffledOutSample(nbPoints, learningOutputSample.getDimension());
  for (UnsignedInteger i = 0; i < nbPoints; ++i)
  {
    shuffledInSample[i] = learningInputSample[indices[i]];
    shuffledOutSample[i] = learningOutputSample[indices[i]];
  }

  // for each fold:
  for (UnsignedInteger i = 0; i < nbFolds_; ++i)
  {
    if (stopRequested_)
    {
      kFoldValidation_ = false;
      return;
    }

    const int progressValue = (int) (i * 100 / nbFolds_);
    informationMessage_ = "The K-Fold validation is running.\nProgression: " + (OSS() << progressValue).str() + "%";
    notifyMessageUpdated();

    // get bounds of the fold_i
    const UnsignedInteger beginIndex = nbPoints / nbFolds_ * i;
    // if nbPoints%nbFolds != 0, we take the last values
    const UnsignedInteger endIndex = (i != nbFolds_ - 1 ? nbPoints / nbFolds_ * (i + 1) : nbPoints);

    // learning samples
    Sample learningInSample(shuffledInSample);
    learningInSample.erase(beginIndex, endIndex);
    Sample learningOutSample(shuffledOutSample);
    learningOutSample.erase(beginIndex, endIndex);

    // build and run MetaModel Algorithm
    const Function function(runAlgo(learningInSample, learningOutSample));

    // test samples
    const Sample testInputSample(shuffledInSample, beginIndex, endIndex);
    const Sample testOutputSample(shuffledOutSample, beginIndex, endIndex);

    // fill result
    const Sample tempMetaModelSample(function(testInputSample));
    for (UnsignedInteger j = 0; j < (endIndex - beginIndex); ++j)
    {
      metaModelSample[indices[beginIndex + j]] = tempMetaModelSample[j];
    }

    // compute Q2
    Point tempResiduals;
    Point tempQ2;
    computeError(tempMetaModelSample, testOutputSample, tempResiduals, tempQ2);
    residuals += tempResiduals;
    q2 += tempQ2;
  }

  // fill result
  result.kFoldValidation_.outputSample_ = learningOutputSample;
  result.kFoldValidation_.metaModelSample_ = metaModelSample;
  // compute the mean of the q2
  result.kFoldValidation_.mse_ = residuals / nbFolds_;
  result.kFoldValidation_.q2_ = q2 / nbFolds_;

  result.kFoldValidation_.parameters_ = getKFoldValidationParameters();
}


void MetaModelAnalysis::computeLOOValidation(MetaModelAnalysisResult& result,
                                             const Sample& learningInputSample,
                                             const Sample& learningOutputSample)
{
  informationMessage_ = "The Leave-one-out validation is running.";
  notifyMessageUpdated();

  // initialize result
  Sample metaModelSample(learningInputSample.getSize(), learningOutputSample.getDimension());

  for (UnsignedInteger i = 0; i < learningInputSample.getSize(); ++i)
  {
    if (stopRequested_)
    {
      leaveOneOutValidation_ = false;
      return;
    }

    const int progressValue = (int) (i * 100 / learningInputSample.getSize());
    informationMessage_ = "The Leave-one-out validation is running.\nProgression: " + (OSS() << progressValue).str() + "%";
    notifyMessageUpdated();

    // learning samples : remove input_i
    Sample foldInputSample(learningInputSample);
    foldInputSample.erase(i);
    Sample foldOutputSample(learningOutputSample);
    foldOutputSample.erase(i);

    // build and run MetaModel Algorithm
    const Function function(runAlgo(foldInputSample, foldOutputSample));

    // evaluate output at input_i
    metaModelSample[i] = function(learningInputSample[i]);
  }
  // fill result
  result.looValidation_.outputSample_ = learningOutputSample;
  result.looValidation_.metaModelSample_ = metaModelSample;

  // compute Q2
  computeError(result.looValidation_.metaModelSample_, learningOutputSample, result.looValidation_.mse_, result.looValidation_.q2_);
}

PhysicalModel MetaModelAnalysis::getMetaModel() const
{
  throw NotYetImplementedException(HERE) << "This function is only defined in children classes";
}


bool MetaModelAnalysis::canBeLaunched(String &errorMessage) const
{
  return MetaModelAnalysis::CanBeLaunched(errorMessage, designOfExperiment_);
}


bool MetaModelAnalysis::CanBeLaunched(String &errorMessage, const DesignOfExperiment &doe)
{
  if (!DesignOfExperimentAnalysis::CanBeLaunched(errorMessage, doe))
    return false;
  // doe must have in/output data
  if (!doe.getOutputSample().getSize() || !doe.getInputSample().getSize())
    errorMessage = "The design of experiments must contain data for input and output variables.";
  return errorMessage.empty();
}

/* String converter */
String MetaModelAnalysis::__repr__() const
{
  OSS oss;
  oss << DesignOfExperimentAnalysis::__repr__()
      << " analyticalValidation=" << analyticalValidation()
      << " testSampleValidation=" << testSampleValidation()
      << " kFoldValidation=" << kFoldValidation()
      << " leaveOneOutValidation=" << leaveOneOutValidation()
      << " test sample parameters=" << getTestSampleValidationParameters()
      << " k-Fold parameters=" << getKFoldValidationParameters();
  return oss;
}


/* Method save() stores the object through the StorageManager */
void MetaModelAnalysis::save(Advocate& adv) const
{
  DesignOfExperimentAnalysis::save(adv);
  adv.saveAttribute("analyticalValidation_", analyticalValidation_);
  adv.saveAttribute("testSampleValidation_", testSampleValidation_);
  adv.saveAttribute("kFoldValidation_", kFoldValidation_);
  adv.saveAttribute("leaveOneOutValidation_", leaveOneOutValidation_);
  adv.saveAttribute("percentageTestSample_", percentageTestSample_);
  adv.saveAttribute("seedTestSample_", seedTestSample_);
  adv.saveAttribute("nbFolds_", nbFolds_);
  adv.saveAttribute("seedKFold_", seedKFold_);
}


/* Method load() reloads the object from the StorageManager */
void MetaModelAnalysis::load(Advocate& adv)
{
  DesignOfExperimentAnalysis::load(adv);
  adv.loadAttribute("analyticalValidation_", analyticalValidation_);
  adv.loadAttribute("testSampleValidation_", testSampleValidation_);
  adv.loadAttribute("kFoldValidation_", kFoldValidation_);
  adv.loadAttribute("leaveOneOutValidation_", leaveOneOutValidation_);
  adv.loadAttribute("percentageTestSample_", percentageTestSample_);
  adv.loadAttribute("seedTestSample_", seedTestSample_);
  adv.loadAttribute("nbFolds_", nbFolds_);
  adv.loadAttribute("seedKFold_", seedKFold_);
}
}
