/* What the program calls and the test does not care about. */
#define NOTHING(name) long name(void) { return 0; }
#define FAILS(name) long name(void) { return -1; }
NOTHING(sceCommonDialogInitialize) NOTHING(sceSysmoduleLoadModule) NOTHING(sceSysmoduleLoadModuleInternal) NOTHING(sceLncUtilInitialize) NOTHING(sceLncUtilKillApp)
FAILS(sceLncUtilGetAppTitleId) FAILS(sceSystemServiceGetAppIdOfBigApp) FAILS(sceSystemServiceGetAppIdOfMiniApp) FAILS(sceSystemServiceKillApp)
FAILS(sceImeDialogInit) FAILS(sceImeDialogTerm) FAILS(sceImeDialogGetStatus) FAILS(sceImeDialogGetResult) NOTHING(sceKernelDebugOutText) NOTHING(sceKernelSendNotificationRequest)
FAILS(sceRtcGetCurrentClockLocalTime) FAILS(sceSslInit) FAILS(sceNetPoolCreate) FAILS(sceHttpInit) FAILS(sceHttpsLoadCert) FAILS(sceHttpSetSendTimeOut) FAILS(sceHttpSetRecvTimeOut)
FAILS(sceHttpSetResolveTimeOut) FAILS(sceHttpSetConnectTimeOut) FAILS(sceHttpSendRequest) FAILS(sceHttpReadData) FAILS(sceHttpGetStatusCode) FAILS(sceHttpDeleteTemplate)
FAILS(sceHttpDeleteRequest) FAILS(sceHttpDeleteConnection) FAILS(sceHttpCreateTemplate) FAILS(sceHttpCreateRequestWithURL) FAILS(sceHttpCreateConnectionWithURL) FAILS(sceHttpGetLastErrno) FAILS(sceHttpsGetSslError)
FAILS(sceUserServiceGetForegroundUser)
NOTHING(sceSystemServiceHideSplashScreen)
#ifndef WITH_DCORD
int sceKernelLoadStartModule() { return 1; } /* sceKernelDlsym in run.cpp says what is in it */
#endif
