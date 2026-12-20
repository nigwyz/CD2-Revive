#include "overlay/state.h"

namespace troy::state {

Runtime& Get() {
    static Runtime runtime;
    return runtime;
}

}  // namespace troy::state
