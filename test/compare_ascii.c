/* Compare two ASCII STL files token by token.  Numbers are compared with a
   tolerance, all other tokens must match exactly.  This keeps tests stable
   across compilers and libm versions, which may differ in the last digits
   of trigonometric results.

   Facet normals get a looser absolute tolerance (they are unit vectors
   computed from float vertices) and are not compared at all for degenerate
   facets, whose normal is undefined and depends on rounding noise.

   Usage: compare_ascii <expected> <actual> */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REL_TOL         1e-5
#define ABS_TOL         1e-6
#define NORMAL_ABS_TOL  1e-4
#define DEGENERATE_TOL  1e-5

static int
is_number(const char *s, double *v) {
  char *end;
  *v = strtod(s, &end);
  return end != s && *end == '\0';
}

static int
close_enough(double a, double b, double abs_tol) {
  return fabs(a - b) <= abs_tol + REL_TOL * fmax(fabs(a), fabs(b));
}

/* Facet is degenerate if |e1 x e2| is tiny relative to |e1| * |e2|. */
static int
is_degenerate(const double v[9]) {
  double e1[3], e2[3], c[3];
  int i;
  for (i = 0; i < 3; i++) {
    e1[i] = v[3 + i] - v[i];
    e2[i] = v[6 + i] - v[i];
  }
  c[0] = e1[1] * e2[2] - e1[2] * e2[1];
  c[1] = e1[2] * e2[0] - e1[0] * e2[2];
  c[2] = e1[0] * e2[1] - e1[1] * e2[0];
  return sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]) <=
         DEGENERATE_TOL * sqrt(e1[0] * e1[0] + e1[1] * e1[1] + e1[2] * e1[2]) *
                          sqrt(e2[0] * e2[0] + e2[1] * e2[1] + e2[2] * e2[2]);
}

int
main(int argc, char **argv) {
  FILE *fe, *fa;
  char te[256], ta[256];
  double ve, va;
  double ne[3], na[3];   /* current facet normal, expected / actual */
  double vert[9];        /* current facet vertices (expected) */
  int in_normal = 0;     /* index+1 of next normal component, 0 if none */
  int n_vert = 0;
  long n = 0;
  int re, ra, i;

  if (argc != 3) {
    fprintf(stderr, "Usage: %s <expected> <actual>\n", argv[0]);
    return 2;
  }
  fe = fopen(argv[1], "r");
  fa = fopen(argv[2], "r");
  if (fe == NULL || fa == NULL) {
    perror("compare_ascii: cannot open input");
    return 2;
  }

  for (;;) {
    re = fscanf(fe, "%255s", te);
    ra = fscanf(fa, "%255s", ta);
    if (re != ra) {
      fprintf(stderr, "Files differ in length after token %ld\n", n);
      return 1;
    }
    if (re != 1) break;
    n++;

    if (is_number(te, &ve) && is_number(ta, &va)) {
      if (in_normal) {
        /* Defer the check until all vertices of the facet are known */
        ne[in_normal - 1] = ve;
        na[in_normal - 1] = va;
        in_normal = in_normal == 3 ? 0 : in_normal + 1;
        continue;
      }
      if (n_vert < 9) vert[n_vert++] = ve;
      if (!close_enough(ve, va, ABS_TOL)) {
        fprintf(stderr, "Token %ld: %s != %s\n", n, te, ta);
        return 1;
      }
      continue;
    }

    if (strcmp(te, ta) != 0) {
      fprintf(stderr, "Token %ld: '%s' != '%s'\n", n, te, ta);
      return 1;
    }
    if (strcmp(te, "normal") == 0) {
      in_normal = 1;
      n_vert = 0;
    } else if (strcmp(te, "endfacet") == 0 && n_vert == 9 &&
               !is_degenerate(vert)) {
      for (i = 0; i < 3; i++) {
        if (!close_enough(ne[i], na[i], NORMAL_ABS_TOL)) {
          fprintf(stderr, "Facet normal before token %ld: %g != %g\n",
                  n, ne[i], na[i]);
          return 1;
        }
      }
    }
  }
  return 0;
}
