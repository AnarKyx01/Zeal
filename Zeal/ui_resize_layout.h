#pragma once

namespace Zeal::ResizeLayout {
// Child coordinates are local; the native client rectangle is in screen
// coordinates. Derive the real child origin rather than assuming the outer
// rectangle and the drawable client area have the same right edge.
constexpr int right_anchor_delta(int client_right, int reference_screen_left,
                                 int reference_local_left, int design_right,
                                 int padding=5) {
  return client_right-(reference_screen_left-reference_local_left)-design_right-padding;
}
}
