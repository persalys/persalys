// SWIG file CalibrationAnalysis.i

%{
#include "persalys/CalibrationAnalysis.hxx"
%}

%include CalibrationAnalysis_doc.i

%ignore PERSALYS::CalibrationAnalysis::updateParameters;
%ignore PERSALYS::CalibrationAnalysis::BuildDefaultErrorCovariance;

%copyctor PERSALYS::CalibrationAnalysis;

%include persalys/CalibrationAnalysis.hxx
