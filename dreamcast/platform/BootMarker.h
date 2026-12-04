#pragma once

namespace dc {
void bootMarker(unsigned milestone, const char *label, bool glReady = false);
void bootDiagnostic(unsigned milestone, int result, const char *label);
}
