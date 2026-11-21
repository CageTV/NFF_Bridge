/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#pragma once

// NFF's MCM pages inside the SKSE Menu Framework. Stage 0: read-only mirror, values read through the Papyrus VM.
namespace Mcm
{
	void Load();                   // option table + labels (game data loaded)
	void Refresh();                // game thread, about once a second: reads the values of the pages that are open
	void RegisterPages();          // adds the page items to the menu section
	bool Available();              // table loaded
}
