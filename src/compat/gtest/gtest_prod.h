// Replacement for the GoogleTest header of the same name: the Athena headers declare their unit
// tests as friends, and lorentzet does not build those tests.
#ifndef LORENTZET_COMPAT_GTEST_PROD_H
#define LORENTZET_COMPAT_GTEST_PROD_H

#define FRIEND_TEST(test_case_name, test_name) static_assert(true, "")

#endif
