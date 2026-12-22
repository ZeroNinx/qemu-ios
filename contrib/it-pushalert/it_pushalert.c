/*
 * it_pushalert: suppress only SpringBoard's missing-push-identity alert.
 *
 * Locally activated emulated devices have no Apple APS identity. Apps that
 * register for remote notifications otherwise reopen this alert indefinitely.
 * Keep alert construction intact and suppress only activation: some callers
 * require a real object, so returning nil from the initializer is unsafe.
 */
typedef void *ID;

extern void *dlopen(const char *path, int mode);
extern void *dlsym(void *handle, const char *name);
extern int open(const char *path, int flags, ...);
extern long write(int fd, const void *buf, unsigned long n);
extern int close(int fd);

static void suppress_activation(ID self, ID cmd)
{
    static int noted;
    (void)self;
    (void)cmd;
    if (!noted) {
        static const char line[] = "it_pushalert: hid the missing APS identity alert\n";
        int fd = open("/dev/console", 1);
        if (fd >= 0) {
            write(fd, line, sizeof(line) - 1);
            close(fd);
        }
        noted = 1;
    }
}

__attribute__((constructor)) static void install(void)
{
    void *objc = dlopen("/usr/lib/libobjc.dylib", 1);
    ID (*getClass)(const char *) = (ID (*)(const char *))dlsym(objc, "objc_getClass");
    ID (*selector)(const char *) = (ID (*)(const char *))dlsym(objc, "sel_registerName");
    ID (*replaceMethod)(ID, ID, ID, const char *) =
        (ID (*)(ID, ID, ID, const char *))dlsym(objc, "class_replaceMethod");
    ID cls;

    if (!getClass || !selector || !replaceMethod) {
        return;
    }
    cls = getClass("SBRemoteNotificationNeedIdentityAlert");
    if (cls) {
        replaceMethod(cls, selector("activate"), (ID)&suppress_activation, "v8@0:4");
    }
}
