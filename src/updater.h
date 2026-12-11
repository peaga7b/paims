#ifndef PAIMS_UPDATER_H
#define PAIMS_UPDATER_H
enum { UPD_IDLE, UPD_CHECKING, UPD_LATEST, UPD_DOWNLOADING, UPD_READY, UPD_FAIL };
void UpdStart(const char *version);
int UpdState(void);
const char *UpdRemote(void);
int UpdApplyAndRestart(void);
#endif
