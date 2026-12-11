//                                               -*- C++ -*-
/**
 *  @brief Class to define metamodel validation result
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
#include "persalys/MetaModelValidationResult.hxx"

#include <openturns/PersistentObjectFactory.hxx>

using namespace OT;

namespace PERSALYS
{

CLASSNAMEINIT(MetaModelValidationResult)

static Factory<MetaModelValidationResult> Factory_MetaModelValidationResult;

MetaModelValidationResult::MetaModelValidationResult()
  : PersistentObject()
  , name_("")
{
}


MetaModelValidationResult::MetaModelValidationResult(const String& name)
  : PersistentObject()
  , name_(name)
{
}



MetaModelValidationResult::MetaModelValidationResult(const Sample& metaModelSample,
    const Point& q2,
    const Point& mse)
  : PersistentObject()
  , name_("")
  , metaModelSample_(metaModelSample)
  , q2_(q2)
  , mse_(mse)
{
}


MetaModelValidationResult * MetaModelValidationResult::clone() const
{
  return new MetaModelValidationResult(*this);
}


void MetaModelValidationResult::add(const MetaModelValidationResult& other)
{
  if ((other.getMetaModelOutputSample().getDimension() * other.q2_.getDimension() * other.mse_.getDimension()) != 1)
    throw InvalidArgumentException(HERE) << "Method misused: the result must contain only one result";

  if (!metaModelSample_.getSize())
  {
    name_ = other.getName();
    outputSample_ = other.outputSample_;
    metaModelSample_ = other.metaModelSample_;
    parameters_ = other.getParameters();
  }
  else
  {
    if (metaModelSample_.getSize() != other.metaModelSample_.getSize())
      throw InvalidArgumentException(HERE) << "Method misused: the metamodelSamples must have the same dimension";
    metaModelSample_.stack(other.metaModelSample_);
    if (outputSample_.getSize() && other.outputSample_.getSize())
      outputSample_.stack(other.outputSample_);
  }
  q2_.add(other.q2_[0]);
  mse_.add(other.mse_[0]);
}


String MetaModelValidationResult::getName() const
{
  return name_;
}


PointWithDescription MetaModelValidationResult::getParameters() const
{
  return parameters_;
}


Sample MetaModelValidationResult::getOutputSample() const
{
  return outputSample_;
}


Sample MetaModelValidationResult::getMetaModelOutputSample() const
{
  return metaModelSample_;
}


Point MetaModelValidationResult::getMeanSquaredError() const
{
  return mse_;
}


Point MetaModelValidationResult::getQ2() const
{
  return q2_;
}


/* String converter */
String MetaModelValidationResult::__repr__() const
{
  OSS oss;
  oss << "class=" << GetClassName()
      << " name=" << getName()
      << " parameters=" << getParameters()
      << " mse=" << getMeanSquaredError()
      << " q2=" << getQ2();
  return oss;
}


/* Method save() stores the object through the StorageManager */
void MetaModelValidationResult::save(Advocate& adv) const
{
  PersistentObject::save(adv);
  adv.saveAttribute("name_", name_);
  adv.saveAttribute("parameters_", parameters_);
  adv.saveAttribute("outputSample_", outputSample_);
  adv.saveAttribute("metaModelSample_", metaModelSample_);
  adv.saveAttribute("q2_", q2_);
  adv.saveAttribute("residuals_", mse_);
}


/* Method load() reloads the object from the StorageManager */
void MetaModelValidationResult::load(Advocate& adv)
{
  PersistentObject::load(adv);
  adv.loadAttribute("name_", name_);
  adv.loadAttribute("parameters_", parameters_);
  if (adv.hasAttribute("outputSample_"))
    adv.loadAttribute("outputSample_", outputSample_);
  adv.loadAttribute("metaModelSample_", metaModelSample_);
  adv.loadAttribute("q2_", q2_);
  adv.loadAttribute("residuals_", mse_);
}
}
