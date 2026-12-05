TESTS = \
	test \
	perf

if USE_VALGRIND
TESTS_ENVIRONMENT = valgrind --leak-check=full --quiet --error-exitcode=1
endif

check_PROGRAMS = $(TESTS)

perf_SOURCES = \
	perf.cc

test_SOURCES = \
	test-audio.cc \
	test-export.cc \
	test-fft.cc \
	test-pipeline.cc \
	test-utils.cc \
	test.cc \
	test.h

AM_CPPFLAGS = \
	-include config.h \
	-I$(top_srcdir)/src \
	-DSAMPLES_DIR=\"$(srcdir)/samples\" \
	$(WX_CPPFLAGS) \
	-pthread

AM_CXXFLAGS = \
	$(AVFORMAT_CFLAGS) \
	$(AVCODEC_CFLAGS) \
	$(AVUTIL_CFLAGS) \
	$(WX_CXXFLAGS_ONLY)

LDADD = \
	../src/libspek.a \
	$(AVFORMAT_LIBS) \
	$(AVCODEC_LIBS) \
	$(AVUTIL_LIBS) \
	$(WX_LIBS)

AM_LDFLAGS = \
	-pthread
