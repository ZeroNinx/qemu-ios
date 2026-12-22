/*
 * it_pushalert: suppress only SpringBoard's missing-push-identity alert.
 *
 * Locally activated emulated devices have no Apple APS identity. Apps that
 * register for remote notifications otherwise reopen this alert indefinitely.
 * The dedicated class keeps normal permission and settings alerts untouched.
 */
typedef void *ID;

static ID (*message)(ID, ID, ...);
static ID (*selector)(const char *);

extern void *dlopen(const char *path, int mode);
extern void *dlsym(void *handle, const char *name);
extern int open(const char *path, int flags, ...);
extern long write(int fd, const void *buf, unsigned long n);
extern int close(int fd);

static ID deny_identity_alert(ID self, ID selector, ID application)
{
    static int noted;
    (void)self;
    (void)selector;
    (void)application;
    if (!noted) {
        static const char line[] = "it_pushalert: hid the missing APS identity alert\n";
        int fd = open("/dev/console", 1);
        if (fd >= 0) {
            write(fd, line, sizeof(line) - 1);
            close(fd);
        }
        noted = 1;
    }
    if (self && message && selector) {
        message(self, selector("release"));
    }
    return (ID)0;
}

__attribute__((constructor)) static void install(void)
{
    void *objc = dlopen("/usr/lib/libobjc.dylib", 1);
    ID (*getClass)(const char *) = (ID (*)(const char *))dlsym(objc, "objc_getClass");
    ID (*instanceMethod)(ID, ID) = (ID (*)(ID, ID))dlsym(objc, "class_getInstanceMethod");
    ID (*setImplementation)(ID, ID) = (ID (*)(ID, ID))dlsym(objc, "method_setImplementation");
    ID cls, method;

    message = (ID (*)(ID, ID, ...))dlsym(objc, "objc_msgSend");
    selector = (ID (*)(const char *))dlsym(objc, "sel_registerName");
    if (!getClass || !selector || !message || !instanceMethod || !setImplementation) {
        return;
    }
    cls = getClass("SBRemoteNotificationNeedIdentityAlert");
    if (!cls) {
        return;
    }
    method = instanceMethod(cls, selector("initWithApplication:"));
    if (method) {
        setImplementation(method, (ID)&deny_identity_alert);
    }
}
