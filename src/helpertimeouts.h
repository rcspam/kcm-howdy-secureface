/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

namespace HelperTimeouts
{

// A scan with the CNN detector can take minutes on a slow processor
constexpr int HOWDY_MS = 5 * 60 * 1000;

// What the module waits for the helper. D-Bus gives up after 25 seconds by
// default, with the scan still running; this also leaves time for the password.
constexpr int ACTION_MS = HOWDY_MS + 3 * 60 * 1000;

}
