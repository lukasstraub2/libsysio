#!/usr/bin/perl -w

#
# copy test: Copy a file from src to dest and verify that the new file
#          : is the same as the old
#

use IPC::Open2;

use strict;
use FindBin;
use lib "$FindBin::Bin";
use helper;

sub usage
{
  print "Usage: ./test_copy.pl [-alpha] <src> <dest>: Copy a file from src to dest\n";
  exit(-1);
}

sub process_cmd
{
  my ($src, $dest, $is_alpha) = @_;
  
# Get tests directory
my $testdir = $0;
$testdir =~ s/\/\w+.pl$//;

  eval {
      if ($is_alpha == 0) {
	  open2(\*OUTFILE, \*CMDFILE, "$testdir/test_driver --np");
      } else {
	  open2(\*OUTFILE, \*CMDFILE, "yod -quiet -sz 1 $testdir/test_driver --np");
      }
  };

  if ($@) {
    if ($@ =~ /^open2/) {
      warn "open2 failed: $!\n$@\n";
      return;
    }
    die;

  }

  my $outfh = \*OUTFILE;
  my $cmdfh = \*CMDFILE;

  if ($is_alpha == 0) {
    helper::send_cmd($cmdfh, $outfh, "init", "CALL init\n");
  }
  
  # Get the filesize of src
  my $size = -s $src;
  my $bufsize;

  if ( $size > 1024) { # Arbitrary limit
    $bufsize = 1024;
  } else {
    $bufsize = $size;
  }

  
  # Open src 
  my $cmdstr = '$src = CALL open '."$src O_RDONLY\n";
  helper::send_cmd($cmdfh, $outfh, "open", $cmdstr);

  # Open dest 
  $cmdstr = '$dest = CALL open '."$dest O_RDWR|O_CREAT 7777\n";
  helper::send_cmd($cmdfh, $outfh, "open", $cmdstr);
  
  # Allocate buffer
  $cmdstr = '$buf = ALLOC '."$bufsize\n";
  helper::send_cmd($cmdfh, $outfh, "ALLOC", $cmdstr);

  # Read size bytes from src and write them out to dest
  my $bytes = $size;
  while ($bytes > 0) {
    $cmdstr = 'CALL read $src $buf '."$bufsize\n";
    helper::send_cmd($cmdfh, $outfh, "read", $cmdstr);
    
    my $res = helper::verify_cmd($cmdfh, $outfh, "read");
    my $readb = oct($res);

    # Now write $readb back out to dest
    $cmdstr = 'CALL write $dest $buf '."$readb\n";
    helper::send_cmd($cmdfh, $outfh, "write", $cmdstr);
    
    $res = helper::verify_cmd($cmdfh, $outfh, "write");

    if ($readb != oct($res)) {
      print STDOUT "ERROR!  Read $readb bytes but got back $res bytes\n";
      exit 1;
    }

    $bytes -= $readb;
  } 
   
  # Clean up
  $cmdstr = 'CALL close $src'."\n";
  helper::send_cmd($cmdfh, $outfh, "close", $cmdstr);
  $cmdstr = 'CALL close $dest'."\n";
  helper::send_cmd($cmdfh, $outfh, "close", $cmdstr);

  my $cmpres = system("cmp -s $src $dest");
  if ($cmpres != 0) {
    print STDOUT "ERROR! File $src differs from $dest\n";
    exit 1;
  }

  helper::print_and_exit($cmdfh, $outfh, 0, "copy test successful\n");
}

my $currarg = 0;
my $is_alpha = 0;

if (@ARGV < 2) {
  usage;
} elsif (@ARGV > 2 ) {
  if ($ARGV[$currarg++] eq "-alpha") {
    $is_alpha = 1;
  }
}

my $src = $ARGV[$currarg++];
my $dest = $ARGV[$currarg];


process_cmd($src, $dest, $is_alpha);


exit 0;
