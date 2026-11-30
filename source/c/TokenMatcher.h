#ifndef SPOC_TOKEN_MATCHER_H
#define SPOC_TOKEN_MATCHER_H

/* These results are handled by the layout scanner and never reach Bison. */
enum {
  MATCH_SPACE = 1000,
  MATCH_INVALID,
  MATCH_COMMENT,
  MATCH_BAD_CHARACTER,
  MATCH_UNTERMINATED_CHARACTER,
  MATCH_UNTERMINATED_STRING
};

void EndTokenMatcher(void);
int MatchToken(const char *line, int remaining, int *length);

#endif
