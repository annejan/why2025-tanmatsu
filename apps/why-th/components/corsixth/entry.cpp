// C entry to CorsixTH's main() (compiled as corsixth_main). SPDX-License-Identifier: MIT
int corsixth_main(int argc, char** argv);

extern "C" int corsixth_run(int argc, char** argv) { return corsixth_main(argc, argv); }
