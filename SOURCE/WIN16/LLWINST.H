/* Stable across releases and executable renames. No persistent lock file. */
#ifndef LLWINST_H
#define LLWINST_H
#define LLW_SHELL_CLASS "LLWMAIN"
#define LLW_HTTP_CLASS "LLWHTTP"
/* Caller checks before parsing side effects, opening ports or creating windows. */
static HWND llw_find_other(void){
 static const char *const classes[]={LLW_HTTP_CLASS,LLW_SHELL_CLASS,"LLWHTTP20","LLWIN13","LLWIN12","LLWIN11","LLWIN10","LLWIN09","LLWIN08","LLWIN07","LLWIN06","LLWIN05","LLWGET16","LLWGET15","LLWGET14","LLWBOOT16","LLWBOOT15","LLWBOOT14","LLWPUT16"};
 unsigned i;HWND h;for(i=0;i<sizeof(classes)/sizeof(classes[0]);i++){h=FindWindow(classes[i],NULL);if(h)return h;}return 0;
}
#endif
