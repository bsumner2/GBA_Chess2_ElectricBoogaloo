/** (C) 18 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_UTIL_MACROS_H_
#define _CHESS_UTIL_MACROS_H_

#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

#define DO_PRAGMA(prag) _Pragma(#prag)
#define TOSTR(chars) #chars
#define EXP_TOSTR(m) TOSTR(m)
#define BUILD_MSG(msg)  \
  DO_PRAGMA(message  \
      "[[Build Message @ Line No. " EXP_TOSTR(__LINE__) "]]: " msg)
#define TODO(task) DO_PRAGMA(message "[[TODO]]: " task)

#define BOOKMARK_WORK()  \
  TODO("Left off here: (Line No. " EXP_TOSTR(__LINE__)")")

#define Chess_VA_Helper_Exp(...) Chess_VA_Helper_Exp4(Chess_VA_Helper_Exp4(Chess_VA_Helper_Exp4(Chess_VA_Helper_Exp4(__VA_ARGS__))))
#define Chess_VA_Helper_Exp4(...) Chess_VA_Helper_Exp3(Chess_VA_Helper_Exp3(Chess_VA_Helper_Exp3(Chess_VA_Helper_Exp3(__VA_ARGS__))))
#define Chess_VA_Helper_Exp3(...) Chess_VA_Helper_Exp2(Chess_VA_Helper_Exp2(Chess_VA_Helper_Exp2(Chess_VA_Helper_Exp2(__VA_ARGS__))))
#define Chess_VA_Helper_Exp2(...) Chess_VA_Helper_Exp1(Chess_VA_Helper_Exp1(Chess_VA_Helper_Exp1(Chess_VA_Helper_Exp1(__VA_ARGS__))))
#define Chess_VA_Helper_Exp1(...) __VA_ARGS__
#define Chess_VA_Helper_Prnthsis ()



#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_UTIL_MACROS_H_ */
