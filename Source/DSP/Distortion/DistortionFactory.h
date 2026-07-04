#pragma once

#include <memory>
#include "DistortionModel.h"

// distTypeIndex matches Params::distortionTypeChoices (0 = None).
// All non-None types currently resolve to the same placeholder model; each
// gets its own real WDF implementation behind this factory in a later phase.
std::unique_ptr<DistortionModel> createDistortionModel (int distTypeIndex);
