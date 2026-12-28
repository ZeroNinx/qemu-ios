// Light Touch AppSync, iOS 8 (Darwin 14) direct-load import rebinding.

// Launchd insertion does not reach installd on 12H143, so a weak LC_LOAD_DYLIB
// takes its place. Rebinding is needed on iOS 8 and later, not on older systems.
static int as_needs_rebind(void) {
    const double *cf = dlsym(RTLD_DEFAULT, "kCFCoreFoundationVersionNumber");
    return cf && *cf >= 1100.0;
}
