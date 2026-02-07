/** (C) 21 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_ENGINE_TESTING_H_
#define _CHESS_ENGINE_TESTING_H_
#ifndef RELEASE_BUILD
#include <assert.h>
#endif  /* Non-Release build will have assertions enabled */
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

#ifdef RELEASE_BUILD
#define Chess_Engine_Assert(expr)
#define Chess_Engine_Ensuref(expr, msg_fmt, ...)
#else
__attribute__ (( __noreturn__, __format__ ( __printf__, 5, 6) ))
extern void __ensure_func (const char *file,
                           int line,
                           const char *caller,
                           const char *expr,
                           const char *msg_fmt,
                           ...);
#define Chess_Engine_Assert(expr) assert(expr)
#define Chess_Engine_Ensuref(expr, msg_fmt, ...)  \
  ((expr)?(void)0:__ensure_func (__FILE__, __LINE__, \
						       __ASSERT_FUNC, #expr, msg_fmt __VA_OPT__(, __VA_ARGS__)))
#endif  /* Release build has assertions disabled */



#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_ENGINE_TESTING_H_ */
