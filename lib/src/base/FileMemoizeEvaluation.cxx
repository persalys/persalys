//                                               -*- C++ -*-
/**
 *  @brief The class that implements the composition between numerical
 *        math functions implementations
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

#include "persalys/FileMemoizeEvaluation.hxx"
#include <openturns/PersistentObjectFactory.hxx>
#include <openturns/Cache.hxx>
#include <openturns/BatchFailedException.hxx>
#include <filesystem>

using namespace OT;

namespace PERSALYS
{

CLASSNAMEINIT(FileMemoizeEvaluation)

static const Factory<FileMemoizeEvaluation> Factory_FileMemoizeEvaluation;

/* Default constructor */
FileMemoizeEvaluation::FileMemoizeEvaluation()
  : EvaluationProxy()
  , isCacheEnabled_(true)
{

}

/* Parameter constructor */
FileMemoizeEvaluation::FileMemoizeEvaluation(const Evaluation & evaluation, const FileName & cacheFile)
  : EvaluationProxy(evaluation)
  , cacheFile_(cacheFile)
  , isCacheEnabled_(!cacheFile_.empty())
{
  setEvaluation(evaluation);
}

/* Virtual constructor */
FileMemoizeEvaluation * FileMemoizeEvaluation::clone() const
{
  return new FileMemoizeEvaluation(*this);
}

/** Function implementation accessors */
void FileMemoizeEvaluation::setEvaluation(const Evaluation & evaluation)
{
  evaluation_ = evaluation;
  if (!cacheFile_.empty())
  {
    try
    {
      const Sample cache(Sample::ImportFromTextFile(cacheFile_, ";"));
      if (cache.getDimension() != evaluation.getInputDimension() + evaluation.getOutputDimension())
        throw InvalidDimensionException(HERE) << "Cache dimension has changed. Try clearing cache.";
    }
    catch (const FileNotFoundException &)
    {
      // the file does not exist: write an empty file
      clearCache();
    }
  }

  // disable when the inner evaluation is a FileMemoizeEvaluation too
  FileMemoizeEvaluation * p_FileMemoizeEvaluation = dynamic_cast<FileMemoizeEvaluation*>(evaluation.getImplementation().get());
  if (p_FileMemoizeEvaluation && p_FileMemoizeEvaluation->isCacheEnabled_)
  {
    isCacheEnabled_ = false;
  }
}


void FileMemoizeEvaluation::setCacheFile(const OT::FileName & cacheFile)
{
  cacheFile_ = cacheFile;
  isCacheEnabled_ = !cacheFile_.empty();
  if (!isCacheEnabled_)
    return;

  try
  {
    const Sample cache(Sample::ImportFromTextFile(cacheFile_, ";"));
    if (cache.getDimension() != evaluation_.getInputDimension() + evaluation_.getOutputDimension())
      throw InvalidDimensionException(HERE) << "Cache dimension has changed. Try clearing cache.";
  }
  catch (const FileNotFoundException &)
  {
    // the file does not exist: write an empty file
    clearCache();
  }
}

/* Operator () */
Point FileMemoizeEvaluation::operator() (const Point & inPoint) const
{
  return operator()(Sample(1, inPoint))[0];
}

/* Operator () */
Sample FileMemoizeEvaluation::operator() (const Sample & inSample) const
{
  const UnsignedInteger size = inSample.getSize();
  const UnsignedInteger outDim = getOutputDimension();

  Sample outSample;
  if (isCacheEnabled_)
  {
    // read content of cache
    const Sample cache(importCache());
    const Sample inputCache(getCacheInput(cache));
    const Sample outputCache(getCacheOutput(cache));
    using CacheKeyType = PersistentCollection<Scalar>;
    using CacheValueType = PersistentCollection<Scalar>;
    using CacheType = Cache<CacheKeyType, CacheValueType>;
    CacheType initCache(inputCache.getSize());
    for (UnsignedInteger i = 0; i < inputCache.getSize(); ++ i)
      initCache.add(inputCache[i], outputCache[i]);

    outSample = Sample(size, outDim);
    std::set<Point> uniqueValues;
    Indices toDoIndices;
    for (UnsignedInteger i = 0; i < size; ++ i)
    {
      CacheKeyType inKey(inSample[i].getCollection());
      if (initCache.hasKey(inKey))
      {
        outSample[i] = Point::ImplementationType(initCache.find(inKey));
        ++ hits_;
      }
      else if (!uniqueValues.count(inSample[i]))
      {
        toDoIndices.add(i);
        uniqueValues.insert(inSample[i]);
      }
    }
    Sample toDo(inSample.select(toDoIndices));
    const UnsignedInteger toDoSize = toDo.getSize();

    CacheType tempCache(toDoSize);
    tempCache.enable();
    if (toDoSize > 0)
    {
      try
      {
        const Sample result(evaluation_.operator()(toDo));
        callsNumber_.fetchAndAdd(toDoSize);
        addCacheContent(toDo, result);
        for (UnsignedInteger i = 0; i < toDoSize; ++ i)
          tempCache.add(toDo[i], result[i]);
      }
      catch (const BatchFailedException & exc)
      {
        // rethrow another BatchFailedException, but with updated indices
        // as the original evaluation is called on a subset of the input sample
        callsNumber_.fetchAndAdd(toDoSize);
        const Indices localOkIndices(exc.getSucceededIndices());
        const Indices localFailedIndices(exc.getFailedIndices());
        const Sample localOkSample(exc.getOutputSample());
        const Description localErrorDescription(exc.getErrorDescription());
        Indices failedIndices;
        Description errorDescription;
        Sample okSample(0, outDim);
        okSample.setDescription(evaluation_.getOutputDescription());
        for (UnsignedInteger i = 0; i < localOkIndices.getSize(); ++ i)
          tempCache.add(toDo[localOkIndices[i]], localOkSample[i]);
        std::map<Point, String> failCache;
        for (UnsignedInteger i = 0; i < localFailedIndices.getSize(); ++ i)
          failCache[toDo[localFailedIndices[i]]] = localErrorDescription[i];
        for (UnsignedInteger i = 0; i < size; ++ i)
        {
          const CacheKeyType inKey(inSample[i].getCollection());
          if (initCache.hasKey(inKey))
            okSample.add(outSample[i]);// already retrieved
          else if (tempCache.hasKey(inKey))
            okSample.add(Point::ImplementationType(tempCache.find(inKey)));
          else
          {
            failedIndices.add(i);
            errorDescription.add(failCache[inSample[i]]);
          }
        }
        addCacheContent(toDo.select(localOkIndices), localOkSample);
        const Indices okIndices(failedIndices.complement(size));
        throw BatchFailedException(HERE, failedIndices, errorDescription, okIndices, inSample, okSample) << exc.what();
      }
    }
    // Fill all the output values
    for(UnsignedInteger i = 0; i < size; ++ i)
    {
      CacheKeyType inKey(inSample[i].getCollection());
      if (tempCache.hasKey(inKey))
      {
        outSample[i] = Point::ImplementationType(tempCache.find(inKey));
      }
    }
  }
  else
  {
    // Cache not enabled
    outSample = evaluation_.operator()(inSample);
    callsNumber_.fetchAndAdd(size);
  }

  outSample.setDescription(evaluation_.getOutputDescription());
  return outSample;
}

/* Enable or disable the internal cache */
void FileMemoizeEvaluation::enableCache()
{
  isCacheEnabled_ = true;
}

void FileMemoizeEvaluation::disableCache()
{
  isCacheEnabled_ = false;
}

Bool FileMemoizeEvaluation::isCacheEnabled() const
{
  return isCacheEnabled_;
}

UnsignedInteger FileMemoizeEvaluation::getCacheHits() const
{
  return hits_;
}

Sample FileMemoizeEvaluation::importCache() const
{
  return Sample::ImportFromTextFile(cacheFile_, ";");
}


Sample FileMemoizeEvaluation::getCacheInput(const Sample & cache) const
{
  const UnsignedInteger inputDimension = getInputDimension();
  if (cache.getDimension() != inputDimension + getOutputDimension())
    throw InvalidDimensionException(HERE) << "Cache dimension has changed. Try clearing cache.";

  Indices indices(inputDimension);
  indices.fill();
  return cache.getMarginal(indices);
}


Sample FileMemoizeEvaluation::getCacheOutput(const Sample & cache) const
{
  const UnsignedInteger inputDimension = getInputDimension();
  const UnsignedInteger outputDimension = getOutputDimension();
  if (cache.getDimension() != inputDimension + outputDimension)
    throw InvalidDimensionException(HERE) << "Cache dimension has changed. Try clearing cache.";

  Indices indices(outputDimension);
  for (UnsignedInteger i = 0; i < outputDimension; ++ i)
    indices[i] = inputDimension + i;
  return cache.getMarginal(indices);
}


void FileMemoizeEvaluation::appendCache(const Sample & sample) const
{
  const UnsignedInteger dimension = sample.getDimension();
  const String csvSeparator(";");
#if defined(__cplusplus) && (__cplusplus >= 202002L)
  const std::u8string u8CacheFile(reinterpret_cast<const char8_t*>(cacheFile_.data()),
                                   reinterpret_cast<const char8_t*>(cacheFile_.data() + cacheFile_.size()));
  std::ofstream csvFile(std::filesystem::path{u8CacheFile}, std::ios_base::app);
#else
  std::ofstream csvFile(std::filesystem::u8path(cacheFile_), std::ios_base::app);
#endif
  if (csvFile.fail())
    throw FileOpenException(HERE) << "Could not open file " << cacheFile_;
  csvFile.imbue(std::locale("C"));
  csvFile.precision(16);
  csvFile << std::scientific;
  for (UnsignedInteger i = 0; i < sample.getSize(); ++ i)
  {
    if (dimension > 0)
      csvFile << sample(i, 0);
    for (UnsignedInteger j = 1; j < dimension; ++ j)
      csvFile << csvSeparator << sample(i, j);
    csvFile << "\n";
  }
  csvFile.close();
}


void FileMemoizeEvaluation::addCacheContent(const Sample& inSample, const Sample& outSample) const
{
  const UnsignedInteger inputDimension = getInputDimension();
  const UnsignedInteger outputDimension = getOutputDimension();
  if (inSample.getSize() != outSample.getSize())
    throw InvalidDimensionException(HERE) << "The input and output samples do not contain the same number of points.";
  if (inSample.getDimension() != inputDimension)
    throw InvalidDimensionException(HERE) << "The input sample dimension is different from the evaluation input dimension.";
  if (outSample.getDimension() != outputDimension)
    throw InvalidDimensionException(HERE) << "The output sample dimension is different from the evaluation output dimension.";

  Sample cache(inSample);
  cache.stack(outSample);
  appendCache(cache);
}

Sample FileMemoizeEvaluation::getCacheInput() const
{
  return getCacheInput(importCache());
}

Sample FileMemoizeEvaluation::getCacheOutput() const
{
  return getCacheOutput(importCache());
}

void FileMemoizeEvaluation::clearCache() const
{
  if (isCacheEnabled_)
  {
    Sample cache(0, evaluation_.getInputDimension() + evaluation_.getOutputDimension());
    Description description(getInputDescription());
    for (const String & name : getOutputDescription())
      description.add(name);
    cache.setDescription(description);
    cache.exportToCSVFile(cacheFile_);
  }
  hits_ = 0;
}

Evaluation FileMemoizeEvaluation::getEvaluation() const
{
  return evaluation_;
}

/* Comparison operator */
Bool FileMemoizeEvaluation::operator ==(const FileMemoizeEvaluation & other) const
{
  return evaluation_ == other.evaluation_;
}

/* String converter */
String FileMemoizeEvaluation::__repr__() const
{
  return OSS(true) << evaluation_.getImplementation()->__repr__();
}

String FileMemoizeEvaluation::__str__(const String & offset) const
{
  return OSS(false) << evaluation_.getImplementation()->__str__(offset);
}

OT::FileName FileMemoizeEvaluation::getCacheFile() const
{
  return cacheFile_;
}


/* Method save() stores the object through the StorageManager */
void FileMemoizeEvaluation::save(Advocate & adv) const
{
  EvaluationProxy::save(adv);
  adv.saveAttribute("cacheFile_", cacheFile_);
  adv.saveAttribute("isCacheEnabled_", isCacheEnabled_);
}

/* Method load() reloads the object from the StorageManager */
void FileMemoizeEvaluation::load(Advocate & adv)
{
  EvaluationProxy::load(adv);
  adv.loadAttribute("cacheFile_", cacheFile_);
  adv.loadAttribute("isCacheEnabled_", isCacheEnabled_);
}

}
