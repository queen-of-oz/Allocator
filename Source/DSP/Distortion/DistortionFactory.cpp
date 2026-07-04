#include "DistortionFactory.h"
#include "CleanBoostModel.h"
#include "FuzzFaceModel.h"
#include "TubeScreamerModel.h"
#include "BossFZ1Model.h"
#include "BigMuffModel.h"

// Indices match Params::distortionTypeChoices:
// { "None", "Fuzz Face (Ge)", "Fuzz Face (Si)", "Tube Screamer", "Blues Driver", "Clean Boost",
//   "Boss FZ-1", "Big Muff" }
std::unique_ptr<DistortionModel> createDistortionModel (int distTypeIndex)
{
    switch (distTypeIndex)
    {
        case 1: return std::make_unique<FuzzFaceModel> (false);
        case 2: return std::make_unique<FuzzFaceModel> (true);
        case 3: return std::make_unique<TubeScreamerModel> (false);
        case 4: return std::make_unique<TubeScreamerModel> (true);
        case 5: return std::make_unique<CleanBoostModel>();
        case 6: return std::make_unique<BossFZ1Model>();
        case 7: return std::make_unique<BigMuffModel>();
        default: return nullptr;
    }
}
