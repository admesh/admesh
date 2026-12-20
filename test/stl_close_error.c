/* stl_close() must free memory after a parse error and be safe to call
 * twice. Leaks and double frees are caught by the ASan CI builds. */
#include <stl.h>

int main(int argc, char **argv) {
  stl_file stl;
  if (argc != 2) return 2;
  stl_open(&stl, argv[1]);
  if (!stl_get_error(&stl)) return 1;
  stl_close(&stl);
  stl_close(&stl);
  return 0;
}
