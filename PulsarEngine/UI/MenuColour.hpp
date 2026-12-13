#ifndef _MENUCOLOUR_
#define _MENUCOLOUR_

#include <kamek.hpp>

namespace nw4r {
namespace lyt {
class Picture;
}//namespace lyt
}//namespace nw4r

namespace Pulsar {
namespace UI {

class MenuColour {
public:
    static void ApplyPictureTheme(nw4r::lyt::Picture* picture);
};

}//namespace UI
}//namespace Pulsar

#endif
