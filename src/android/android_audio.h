// Android extras for the AAudio backend of AudioOut.
#pragma once

namespace AndroidAudio {
void setPaused(bool paused);  // app in the background: stop the stream, drop samples
}
