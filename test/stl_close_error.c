/* stl_close() must free memory even after stl_open() failed to parse.
 * Leaks are reported by the ASan/LSan CI builds. */
#include <stl.h>

int main(int argc, char **argv) {
  stl_file stl;
  if (argc != 2) return 2;
  stl_open(&stl, argv[1]);
  if (!stl_get_error(&stl)) return 1;
  stl_close(&stl);
  return 0;
}
