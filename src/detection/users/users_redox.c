#include "users.h"

const char* ffDetectUsers([[maybe_unused]] FFUsersOptions* options, [[maybe_unused]] FFlist* users) {
    return "User session detection is not supported on Redox";
}
