// ---------------------------------------------------------------------
// main.cpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include <iostream>
#include "system.hpp"

int main(int argc, char* argv[]) {
	system_t *system = new system_t();
    system->reset();

    // optional cartridge: a directory or an *.ion file
    if (argc > 1) {
        system->request_insert(argv[1]);
    }

	system->run();
	delete system;

    return 0;
}
