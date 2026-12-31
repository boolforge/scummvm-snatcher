/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef BLADERUNNER_RESTORED_CONTENT_H
#define BLADERUNNER_RESTORED_CONTENT_H

#include "common/config-manager.h"
#include "common/str.h"

namespace BladeRunner {

inline bool shouldEnableRestoredContent(const Common::String &gameId) {
	bool defaultEnabled = gameId.contains("bladerunner-final");
	return ConfMan.hasKey("restored_content") ? ConfMan.getBool("restored_content") : defaultEnabled;
}

} // End of namespace BladeRunner

#endif
