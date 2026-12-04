#pragma once
namespace dc {
inline float controllerAxis(int raw) {
    if(raw>=-24 && raw<=24)return 0;
    return raw>0 ? float(raw-24)*16.0f/103.0f : float(raw+24)*16.0f/104.0f;
}
}
