#!/usr/bin/perl -w

#
# VERY basic functionality test for sysio.  To run, just type ./test_all.pl
# Absolutely no guarantees for running on alpha/cplant 
#

use strict;

my $alpha_arg = "";
my $is_broke = 1; # Don't test certain areas known to not work on Cplant
if ((@ARGV > 0) && ($ARGV[0] eq "-alpha")) {
  $alpha_arg = "-alpha";
} else {
    my $alpha_env = $ENV{"IS_ALPHA"};
    # If there is no command line arg, check the environment vars
    if ($alpha_env eq "yes") {
	$alpha_arg = "-alpha";
    }
}

# Will use this directory...
system("mkdir -p ./tmp_dir");

my $failures = 0;
my $success = 0;
# Get cwd..
my $cwd = $ENV{PWD};

# Get the sysio dir
my $sysdir = $cwd;
$sysdir =~ s/\/\w+$//;
my $res;

if (($alpha_arg eq "") || ($is_broke == 0)) {
    # Test getdirentries
    $res = `./test_list.pl $alpha_arg $sysdir`;
    chop($res);
    if ($res ne "list test successful") {
	print "Basic getdirentries test failed with message: $res\n";
	$failures++;
    } else {
	print "test_list finished successfully\n";
	$success++;
    }
}

# Test path
my @resarr = `./test_path.pl $alpha_arg $sysdir $cwd $cwd/tmp_dir`;
$res = $sysdir.": d\n";
if ($resarr[0] ne $res) {
    print "path test returned $resarr[0] instead of $res\n";
    $failures++;
} else {
    $res = $cwd.": d\n";
    if ($resarr[1] ne $res) {
	print "path test returned $resarr[1] instead of $res\n";
	$failures++;
    } else {
	$res = $cwd."/tmp_dir: d\n";
	if ($resarr[2] ne $res) {
	    print "path test returned $resarr[2] instead of $res\n";
	    $failures++;
	} else {
	    print "test_path finished successfully\n";
	    $success++;
	}
    }
}

if (($alpha_arg eq "") || ($is_broke == 0)) {
    # Test mount
    $res = `./test_list.pl $alpha_arg -m native:$sysdir $cwd/tmp_dir`;
    chop($res);
    if ($res ne "list test successful") {
	print "Mount test failed with message: $res\n";
	$failures++;
    } else {
	$success++;
	print "test_mount finished successfully\n";
    }

    # Test getcwd
    $res = `./test_getcwd.pl $alpha_arg $sysdir`;
    chop($res);
    if ($res ne "getcwd test successful") {
	print "getcwd test failed with message: $res\n";
	$failures++;
    } else {
	$success++;
	print "test_getcwd finished successfully\n";
    }
}

# Test copy
$res = `./test_copy.pl $alpha_arg $sysdir/README $cwd/tmp_dir/README`;
chop($res);
if ($res ne "copy test successful") {
  print "copy test failed with message: $res\n";
  $failures++;
} else {
  $success++;
  print "test_copy finished successfully\n";
}

# Test stats
$res = `./test_stats.pl $alpha_arg $cwd/tmp_dir/README`;
chop($res);
if ($res ne "stat test successful") {
  print "stat test failed with message: $res\n";
  $failures++;
} else {
  $success++;
  print "test_stats finished successfully\n";
}

# Test stdfd
$res = `./test_stdfd.pl $alpha_arg foo_dir`;
chop($res);
if ($res ne "test_stdfd successful") {
  print "stdfd test failed with message: $res\n";
  $failures++;
} else {
  $success++;
  print "test_stdfd finished successfully\n";
}

print "$failures tests failed and $success tests succeeded\n";

# cleanup
system(`rm -rf tmp_dir`);

exit $failures;
