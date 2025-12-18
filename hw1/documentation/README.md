# Homework 1 - CSE 320 - Fall 2025
#### Professor Eugene Stark

### **Due Date: Friday 09/19/2025 @ 11:59pm**

**Read the entire doc before you start**

# Introduction

In this assignment, you will write a program, called `dosiero`,
which will function as a kind of "swiss army knife" for accessing disk images
formatted with the filesystem used in the Bell Labs research versions 5 and 6
of Unix, from the mid-1970's.
The `dosiero` program will be able to list the pathnames of files stored in the
filesystem, resolve pathnames to "i-numbers" (discussed below), reverse map a given
i-number to a pathname, extract the contents of individual files specified either
by pathname or by i-number, and serialize a specified portion of the filesystem
in a format compatible with the traditional `cpio` utility.
In addition, `dosiero` will also provide a filesystem consistency checking mode,
in which it examines the content of a filesystem image and reports on various
kinds of inconsistencies (failures of metadata invariants) that might be present.
The goal of this homework is to familiarize yourself with C programming,
with a focus on input/output, strings in C, bitwise manipulations,
and the use of pointers.
Writing C code to access the content of a Unix filesystem image poses a realistic
and challenging exercise involving these topics.

> :nerd: Reference for pointers: [https://beej.us/guide/bgc/html/#pointers](https://beej.us/guide/bgc/html/#pointers).

For all assignments in this course, you **MUST NOT** put any of the functions
that you write into the `main.c` file.  The file `main.c` **MUST ONLY** contain
`#include`s, local `#define`s and the `main` function.  The reason for this
restriction has to do with our use of the Criterion library to test your code
(this is discussed further at the end of this document).
Beyond this, you may have as many or as few additional `.c` files in the `src`
directory as you wish.  Also, you may declare as many or as few headers as you wish.
Note, however, that header and `.c` files distributed with the assignment base code
often contain a comment at the beginning which states that they are not to be
modified.  **PLEASE** take note of these comments and do not modify any such files,
as they will be replaced by the original versions during grading.

## Use of Coding Resources (and AI)

As laid out in the course syllabus, the default requirement in this course is that
you are expected to write your own code: you are not permitted to submit source code
that you did not write yourself, except for any code that is distributed as part
of the basecode repository, or code for which written permission has explicitly been given.
You are also not permitted to use library functions other than those provided
as part of the official Linux Mint software environment for the course.

However, *for this assignment only* I am making the following modification
to the normal requirements:

> **You may use AI tools to help you understand this assignment and to produce the
  code for it.**

What I mean here is that in the process of working on this assignment, if you find
it helpful to use AI to help you code, you may do so, and it will be permissible
for your submission to contain portions that were produced in this way.
However, what you submit must still not use any library functions other than those
provided as part of the official software environment for this course, nor may
it include pre-existing code downloaded from the Internet.
Also, any code you use AI to generate must have been produced by you personally
prompting the AI tool, and not coded by any other person or coded by an AI tool
under the prompting of some person other than you.

This is the first time I am trying out an assignment to be performed under these
conditions, so I do not exactly know what the results will be.
I do know that over the past semester or two I have seen a substantial increase
in student submission of AI-generated code, even though this has been expressly prohibited.
I do not feel that using AI to shortcut the assignments is the proper way to develop
good coding skills, but I can't ignore the fact that this has become a serious issue
that requires some adaptation to be made.
The "down side" of this change is that I feel it only makes sense to do it in
conjunction with corresponding changes to the type and difficulty level of
the assignments given.  In the past, I have typically tried to specify a program
that students are to write down to the level of at least some of the internal functions.
My feeling has been that, not only does this provide more structure and fewer ways
to go wrong, but it also makes it possible for me to use unit testing techniques
to make a more refined assessment of the level of functionality of student submissions.
On the other hand, specifying code down to the level of internal functions makes it simpler
to just feed the specifications into an AI tool and have a good chance of getting
automatically generated working code for each of these functions.  There is little
learning engendered by such an approach.  So I have decided:
(1) to increase the overall difficulty level of the present assignment as compared
to previous semesters;
(2) to refrain from specifying any internal details of the program; and
(3) to try to give in the assignment handout only fairly terse explanations of
background material and the required program functionality, without saying too
much about **how** you might go about implementing this functionality.
I expect that you might well find it useful to consult AI systems and other online
resources to aid in your understanding of background material, if you don't
find my terse explanations here to be complete enough.

> :scream:  Many students will find this to be a relatively challenging project.
> It is extremely unlikely that anyone will be able to just read through the handout
> materials and then sit down and write the code.  I also do not expect that you will
> be able to produce an adequately functioning implementation by just asking an AI tool
> to do it for you.  You should certainly expect to have to spend time to understand the
> background material and to experiment with the data files you have been provided,
> so that you can write the code (and also review and understand any code that you might
> have had an AI tool produce).  This experimentation  will take time, so you need get started
> on it as soon as possible and allocate time regularly over the next few weeks in order
> to be able to have a working implementation for at least part of the specifications
> by the time the due date arrives.

# Getting Started

Fetch base code for `hw1` as described in `hw0`. You can find it at this link:
[https://gitlab02.cs.stonybrook.edu/cse320/hw1](https://gitlab02.cs.stonybrook.edu/cse320/hw1).

Both repos will probably have a file named `.gitlab-ci.yml` with different contents.
Simply merging these files will cause a merge conflict. To avoid this, we will
merge the repos using a flag so that the `.gitlab-ci.yml` found in the `hw1`
repo will replace the `hw0` version.  To merge, use this command:

```
git merge -m "Merging HW1_CODE" HW1_CODE/master --strategy-option=theirs
```

> :scream: Based on past experience, many students will either ignore the above command or forget
> to use it.  The result will be a **merge conflict**, which will be reported by git.
> Once a merge conflict has been reported, it is essential to correct it before committing
> (or to abort the merge without committing -- use `git merge --abort` and go back and try again),
> because git will have inserted markers into the files involved indicating the locations of the
> conflicts, and if you ignore this and commit anyway, you will end up with corrupted files.
> You should consider it important to read up at an early stage on merge conflicts with git and
> how to resolve them properly.

Here is the structure of the base code:

<pre>
.
├── .gitlab-ci.yml
└── hw1
    ├── .gitignore
    ├── hw1.sublime-project
    ├── include
    │   ├── debug.h
    │   └── dosiero.h
    ├── Makefile
    ├── rsrc
    │   ├── unix2-v6-rk.img
    │   └── unix-v5-boot.img
    ├── src
    │   ├── dosiero.c
    │   └── main.c
    └── tests
        ├── basecode_tests.c
        ├── rsrc
        │   ├── canonical_path_465
        │   │   ├── ref.err
        │   │   └── ref.out
        │   ├── empty_args
        │   │   └── ref.out
        │   ├── extract_etc_passwd
        │   │   ├── ref.err
        │   │   └── ref.out
        │   ├── help_only
        │   │   ├── ref.err
        │   │   └── ref.out
        │   ├── list_usr_sys
        │   │   ├── ref.err
        │   │   └── ref.out
        │   └── resolve_usr_sys_ken
        │       ├── ref.err
        │       └── ref.out
        ├── test_common.c
        └── test_common.h
</pre>

- The `.gitlab-ci.yml` file is a file that specifies "continuous integration" testing
to be performed by the GitLab server each time you push a commit.  Usually it will
be configured to check that your code builds and runs, and that any provided unit tests
are passed.  You are free to change this file if you like.

> :scream:  The CI testing is for your own information; it does not directly have
> anything to do with assignment grading or whether your commit has been properly
> pushed to the server.  If some part of the testing fails, you might see the somewhat
> misleading message "commit failed" on the GitLab web interface.
> This does **not** mean that "your attempt to commit has failed" or that "your commit
> didn't get pushed to the server"; the very fact that the testing was triggered at
> all means that you successfully pushed a commit.  Rather, it means that "the CI tests
> performed on a commit that you pushed did not succeed".  The purpose of the tests are
> to alert you to possible problems with your code; if you see that testing has failed
> it is worth investigating why that has happened.  However, the tests can sometimes
> fail for reasons that are not your fault; for example, the entire CI "runner" system
> may fail if someone submits code that fills up the system disk, and I have observed
> what I believe to be concurrency bugs in the runner system that sometimes cause
> sporadic failures.  You should definitely try to understand why the tests have failed
> if they do, but it is not necessary to be overly obsessive about them.

- The `.gitignore` file is a file that tells `git` to ignore files with names
matching specified patterns, so that they don't accidentally end up getting
committed to the repository.

- The `hw1.sublime-project` file is a "project file" for use by the Sublime Text editor.
It is included to try to help Sublime understand the organization of the project so that
it can properly identify errors as you edit your code.

- The `Makefile` is a configuration file for the `make` build utility, which is what
you should use to compile your code.  In brief, `make` or `make all` will compile
anything that needs to be, `make debug` does the same except that it compiles the code
with options suitable for debugging, and `make clean` removes files that resulted from
a previous compilation.  These "targets" can be combined; for example, you would use
`make clean debug` to ensure a complete clean and rebuild of everything for debugging.

- The `include` directory contains C header files (with extension `.h`) that are used
by the code.  Note that these files will sometimes contain `DO NOT MODIFY` instructions
at the beginning.  You should observe these notices carefully where they appear.

- The `src` directory contains C source files (with extension `.c`).

- The `tests` directory contains C source code (and sometimes headers and other files)
that are used by the Criterion tests.

- The `rsrc` directory contains some disk images provided for testing purposes.
  The `unix-v5-boot.img` file is used as an example in the discussion below.
  The `unix2-v6-rk.img` file is an image from a filesystem made with Unix v6.
  Your program should be compatible with this one, as well.

## A Note about Program Output

What a program does and does not print is VERY important.
In the UNIX world stringing together programs with piping and scripting is
commonplace. Although combining programs in this way is extremely powerful, it
means that each program must not print extraneous output. For example, you would
expect `ls` to output a list of files in a directory and nothing else.
Similarly, your program must follow the specifications for normal operation.
One part of our grading of this assignment will be to check whether your program
produces EXACTLY the specified output.  If your program produces output that deviates
from the specifications, even in a minor way, or if it produces extraneous output
that was not part of the specifications, it will adversely impact your grade
in a significant way, so pay close attention.

> :scream: Use the debug macro `debug` (described in the 320 reference document in the
> Piazza resources section) for any other program output or messages you many need
> while coding (e.g. debugging output).

# Part 1: Program Operation and Argument Validation

Your program will be a command-line utility which when invoked will access a file
containing a disk image and perform various kinds of operations involving this
disk image.  Normal results produced by the program will be output to the standard
output.  In case of successful execution, your program should terminate with exit status
`EXIT_SUCCESS`.  In case of any error, your program should print a one-line message
describing the error to the standard error output, and your program should terminate
with exit status `EXIT_FAILURE`.
Unless the program has been compiled for debugging (using `make debug`), in a successful
run that exits with `EXIT_SUCCESS` no unspecified output may be produced by the program.

The specific usage scenarios for your program are as follows:

<pre>
bin/dosiero -h [any other number or type of arguments]
    -h                                  Help: displays this help menu

bin/dosiero [-f filename ] [-x | -r | -p | -l | -a | -c] [-i | -n] [non-option arguments]
    -f filename                         Specify disk image file (required)
    -x [-i | -n] i-number-or-pathname   Extract contents of a file
    -r pathname                         Resolve pathname to i-number
    -p i-number                         Reverse-map i-number to pathname
    -l [-i | -n] i-number-or-pathname   Show hierarchy below specified directory
    -a                                  Serialize hierarchy to stdout
    -c                                  Perform filesystem consistency checking
</pre>

* If `-h` is specified, then it must be the first argument on the command line, and any
other arguments are ignored.  In this case, the program prints a "Usage" help message
to the standard error output and then exits with status `EXIT_SUCCESS`.

* If `-h` is not specified, then the invocation must match the second scenario.
Note that the square brackets in the description are not part of what the user types,
but rather are used to indicate that the enclosed arguments are optional.
The `|` is conventionally used in this kind of description to indicate a choice between
alternatives.

* Aside from `-h`, which if present must be the first option, the options may be given in
any order, even after the occurrence of non-option arguments.

* The `-f` option must always be present and be immediately followed by the pathname of the
disk image file that the program is to operate upon.

* The options `-x`, `-r`, `-p`, `-l`, `-a` and `-c` are used to specify the major
operation mode of the program (like selecting a particular tool of the swiss army knife)
and exactly one of them must be specified in a valid invocation of the program.
The `-i` and `-n` are option flags that modify the way the non-option arguments
are interpreted in the `-x` (extract) and `-l` (list) modes of operation.
Exactly one of `-i` or `-n` must be specified for these modes; for other modes
the presence of either of these options is an error.
None of the options are permitted to occur more than once.

> :nerd: Reference for command line arguments: [https://beej.us/guide/bgc/html/#command-line-arguments](https://beej.us/guide/bgc/html/#command-line-arguments).

Upon invocation, before doing any actual processing, the program will check the arguments
to determine whether the invocation is valid.  In case of an invalid invocation, the
program will print a `Usage:` message to `stderr` and terminate with status `EXIT_FAILURE`.
Otherwise, the next step is to open the disk image file.  If this is not successful,
the program will print a one-line error message to `stderr` and terminate with status `EXIT_FAILURE`.
Once the disk file has been successfully opened, the program will proceed to perform the
processing for the specified mode of operation.
The various processing modes are described below.  Note that the description contains
various terms ("inode", "canonical pathname", *etc.*) which have not yet been defined.
The meanings of these terms are discussed later, so you will need to read the whole document
and then come back here to fully understand what is being said.

* The `-r` (resolve) mode requires exactly one non-option argument (besides the disk
  image filename), which it verifies has the form of an absolute pathname.
  It determines whether the disk image contains any object (file, directory,
  or special file) with this pathname and, if so, it outputs to `stdout` the i-number
  of this object on a single line, terminated by a newline character (`'\n'`).

* The `-p` (pathname) mode requires exactly one non-option argument (besides the disk
  image filename), which it verifies to be a numeral that specifies an i-number in the
  valid range of the i-numbers of the disk image.  It also verifies that the inode having
  this i-number is the inode of a directory.  It then determines the canonical absolute
  pathname of this directory (more about this later on) and outputs it to `stdout`
  on a single line terminated by a newline character (`'\n'`).

* The `-x` (extract) mode requires exactly one non-option argument (besides the disk
  image filename) and that exactly one of `-i` or `-n` has been specified.
  It interprets the non-option argument either as an i-number or a pathname,
  it verifies that the disk image contains a corresponding regular file,
  and it outputs the content of that file as a sequence of bytes directly to `stdout`
  **exactly as found** without any modifications or additions (such as newline characters).

* The `-l` (list) mode requires exactly one non-option argument (besides the disk
  image filename) and that exactly one of `-i` or `-n` has been specified.
  It interprets the non-option argument either as an i-number or a pathname,
  it verifies that the disk image contains a corresponding directory,
  and it outputs to `stdout` a list of all the canonical pathnames, relative to the
  specified starting directory, that are valid for the portion of the filesystem below that directory.
  Each pathname is output on a separate line terminated by a single newline character (`'\n'`).
  As the pathnames are relative, instead of starting with `/` they will each begin with
  a pathname component corresponding to one of the entries of the specified directory.
  This means that the output list will include `..` and `.` as pathnames,
  but not any other names for the specified directory.
  The pathnames are output in an order corresponding to a preorder traversal
  of the filesystem hierarchy rooted at the specified directory, treating the entries
  of each directory encountered in the order in which they occur in that directory.
  Pathnames that correspond to directories will end in a terminating `/`;
  pathnames corresponding to regular files or special files other than directories
  will not end in `/`.

* In the `-a` (archive) mode, the program will read from `stdin` a list of absolute
  pathnames (one per line) and it will serialize to `stdout` the named objects
  and their associated metadata.  The serialization used will be the "Portable ASCII"
  (or "`odc`") format compatible with the traditional Unix `cpio` tool.
  For information on this format, please refer to the following web page:

  [https://www.systutorials.com/docs/linux/man/5-cpio/](https://www.systutorials.com/docs/linux/man/5-cpio/).

  All filesystem objects, including regular files and directories, as well as block-structured
  and character-structured special files, will be serialized.  Note that it should
  be possible to use the `cpio` tool to read back the serialized archive that is produced
  and reconstruct the original hierarchy on the host computer (though note that a non-root user
  will not be able to execute the `mknod` system call required to recreate block- or character-structured
  special files).  See `man cpio` on your Linux Mint system for documentation on this tool.

* In the `-c` (check) mode, the program will perform various kinds of consistency checks
  on the filesystem image.
  The output consists of a sequence of lines printed to `stdout`, where each line reports
  a single identified error.
  The required consistency checks and the corresponding error messages are discussed in more
  detail below.  If any errors are discovered, the program will terminate with `EXIT_FAILURE`.
  If no errors are found, the program will terminate with `EXIT_SUCCESS`.

> :scream: The consistency-checking functionality is intended to be an "advanced" feature,
> which you should probably not attempt until you have successfully implemented the other
> modes of operation.

  Here are the specific consistency checks that you are to implement, along with the
  required output in each case:

  * If a directory is found not to have required `.` or `..` entries,
    then your program should report the i-number of the offending directory using output
    of the following form:
    ```
    BAD-DOTS i-number
    ```
  * If an unallocated inode is accessible by a pathname from the root directory,
    then your program should report the pathname using output of the following form:
    ```
    DANGLING pathname
    ```
  * If an inode refers to sector numbers that are not in the range of the data sector
    area of the disk, then your program should output a message of the following form:
    ```
    BAD-BLOCK i-number sector-number
    ```
  * If a directory entry contains an i-number that is not the valid index of any inode
    in the inode area of the disk, then your program should output a message of
    the following form:
    ```
    BAD-ENTRY i-number index
    ```
  * If there is any data sector that is referenced by more than one inode,
    then your program should output a message of the following form:
    ```
    DUPLICATE sector-number
    ```
  * If the link count recorded in an inode does not match the number of actual links
    (directory entries) that refer to it, then your program should output a message of
    the following form:
    ```
    BAD-LINK-COUNT i-number
    ```
  * If some directory other than the root directory has more than one parent,
    (so that the directory hierarchy fails to be a tree), then your program should output
    a message of the following form:
    ```
    MULTI-PARENT i-number
    ```
  * If some allocated inode is inaccessible by any pathname from the root,
    then your program should output a message of the following form:
    ```
    LOST-INODE i-number
    ```
  * If a data sector is neither referenced by an allocated inode nor present in the
    freelist, then your program should output a message of the following form:
    ```
    LOST-BLOCK sector-number
    ```
  * If a data sector is both referenced by an allocated inode and the freelist,
    then your program should output a message of the following form:
    ```
    BAD-FREE-BLOCK sector-number
    ```

# Part 2 (background information): Unix v5/v6 Filesystem Format

The RK05 disk packs used on PDP-11 minicomputers in the mid-1970s
were single-platter, removable media that could hold 2.5MB of data.
The position of the read/write heads was controlled by a voice coil head positioner
that enabled the controller to move the heads to any of 203 different radial positions
(or cylinders).
There were two heads, which permitted data to be read and written
onto both the top and bottom surfaces of the platter;
hence two tracks per cylinder.
Each track contained 12 sectors of 512 bytes each, so that
the total storage capacity of an RK05 pack was 4872 sectors
or 2,494,464 bytes.

The file `rsrc/unix-v5-boot.img` provided with the basecodce is a 2.5MB file consisting
of the image, made on March 21, 1975, of a Unix V5 filesystem on an RK05 disk pack.
In order to comply with the license associated with this image, I have provided
a copy of it <A HREF="Caldera-license.pdf">here</A>.
Here is a listing of the contents of the root directory on the disk, in the format
in which it would be produced by an actual Unix v5 system:

```
total 60
drwxr-xr-x  2 bin       944 Nov 26 18:13 bin
drwxr-xr-x  2 bin        80 Nov 26 18:13 dev
drwxr-xr-x  2 bin       240 Mar 21 12:07 etc
drwxr-xr-x  2 bin       224 Nov 26 18:13 lib
drwxr-xr-x  2 bin        32 Nov 26 18:13 mnt
drwxrwxrwx  2 bin        32 Nov 26 18:13 tmp
-rwxrwxrwx  1 bin     25802 Mar 21 12:07 unix
drwxr-xr-x 14 bin       224 Nov 26 18:13 usr
```

The November dates are in 1974, the March dates are in 1975.
The file `unix` is the bootable binary kernel image
of the Unix V5 system (it is less than 26KB in length, compared
to a modern Linux system whose kernel image is tens of megabytes!).

## The `od` (octal dump) Tool

This is as good a time as any to introduce you to the `od` (octal dump) tool for
displaying the content of a binary file.  You can (should) read the manual page
for this, but for now I will just use it to display the initial part of the
`rsrc/unix-v5-boot.img` file:

```
$ od rsrc/unix-v5-boot.img | less
0000000 000407 000676 000000 000000 000000 000000 000000 000001
0000020 012706 137000 010601 005000 020701 103012 021027 000407
0000040 001002 012700 000020 012021 020127 140000 103774 000116
0000060 005020 020006 103775 012705 137620 012700 000100 004715
0000100 012702 136046 010201 004767 000346 020027 000012 001412
...[elided for brevity]
*
0001000 000120 007640 000060 007014 007013 007012 007011 007010
0001020 007007 007006 007005 007004 007003 007002 007001 007000
0001040 006777 006776 006775 006774 006773 006772 006771 006770
0001060 006767 006766 006765 006764 006763 006762 006761 006760
0001100 006757 006756 006755 006754 006753 006750 006747 006746
...[elided for brevity]
```

> :nerd: As the complete output would be really long, I have piped it into the `less`
> utility to allow it to be displayed one screen at a time.
> (You can type `h` at the `less` prompt to get help information on what
> it can do for you.  Type `q` at the prompt to exit `less`.)
> In the above listing, for brevity I have also elided some data
> that is not relevant to the discussion below.  These sections
> are indicated by `...`.  Note that the `*` is output by `od` to abbreviate
> a section of data that consists entirely of zeroes.

The traditional default behavior of `od` when given no option flags is to display
the file content as 16-bit words printed in octal.
The first column in the output is an octal number giving the offset
(number of bytes) from the beginning of the file of the data that is
displayed in that row.
Following the offset is a display of sixteen octal numbers, corresponding
to the first sixteen bytes of the file.
We can get the data displayed in other formats by specifying option flags
to `od`.  For example, `od -t x1` indicates that we would like the output
to be shown as 8-bit bytes, with values printed in hexadecimal.
Using this command on the `rsrc/unix-v5-boot.img` gives the following
output:

```
0000000 07 01 be 01 00 00 00 00 00 00 00 00 00 00 01 00
0000020 c6 15 00 be 81 11 00 0a c1 21 0a 86 17 22 07 01
0000040 02 02 c0 15 10 00 11 14 57 20 00 c0 fc 87 4e 00
0000060 10 0a 06 20 fd 87 c5 15 90 bf c0 15 40 00 cd 09
0000100 c2 15 26 bc 81 10 f7 09 e6 00 17 20 0a 00 0a 03
...
```

Using `od -c` will interpret the data as ASCII characters.
This is not useful on the initial sector of the disk image, which is the
binary bootstrap program, but it can be helpful for viewing later sectors that
contain directories or perhaps file data.

## The Super Block

Sectors of the RK05 disk are numbered from 0 to 4871.
Sector 0 contains bootstrap code, which is not of particular interest for
this assignment.

Sector 1 of the disk contains the *super block*, which contains information about
the filesystem as a whole that is required in order to interpret the remaining
data on the disk.
The initial portion of this sector appears as follows
(again using `od` to display it):

```
0001000 000120 007640 000060 007014 007013 007012 007011 007010
0001020 007007 007006 007005 007004 007003 007002 007001 007000
0001040 006777 006776 006775 006774 006773 006772 006771 006770
0001060 006767 006766 006765 006764 006763 006762 006761 006760
0001100 006757 006756 006755 006754 006753 006750 006747 006746
```

When individual bytes are displayed using `od -b` it appears
as follows:

```
0001000 120 000 240 017 060 000 014 016 013 016 012 016 011 016 010 016
0001020 007 016 006 016 005 016 004 016 003 016 002 016 001 016 000 016
0001040 377 015 376 015 375 015 374 015 373 015 372 015 371 015 370 015
0001060 367 015 366 015 365 015 364 015 363 015 362 015 361 015 360 015
0001100 357 015 356 015 355 015 354 015 353 015 350 015 347 015 346 015
```

The C structure definition for the format of the super block is as follows
(taken from the system source code in the file <CODE>/usr/sys/filsys.h</CODE>
on the disk image itself):

```c
struct  filsys
{
        int     s_isize;
        int     s_fsize;
        int     s_nfree;
        int     s_free[100];
        int     s_ninode;
        int     s_inode[100];
        char    s_flock;
        char    s_ilock;
        char    s_fmod;
        char    s_ronly;
        int     s_time[2];
	char	s_padding[96];   // Added for clarity
};
```

The PDP-11 is a 16-bit machine, which stores integer values in little-endian format.
In the above structure definition, type `int` refers to a 16-bit integer and
`char` refers to an 8-bit integer.
By comparing the structure definition with the output of `od` you can see that
the `s_isize` field of super block contains an integer value whose least-significant
byte is `0120` (`0x50` in hex) and whose most-significant byte is `000`.
Therefore this field contains the integer value 80 (decimal), which indicates the number
of disk sectors reserved for "inodes" (more on this later).  The inode sectors
are contiguously located immediately after the super block (*i.e.* starting in sector 2
and continuing through sector 81).

In brief, the meaning of each of the fields in the super block is as follows:

* `s_isize` - The number of sectors used for inodes.
* `s_fsize` - The total size, in sectors, of the entire filesystem.  For a boot image
  (like this one), this would typically be smaller than the entire disk, as a portion
  at the end was reserved as a swap area.
* `s_nfree` - The number of sector numbers currently stored in the `s_free[]` array.
* `s_free[100]` - An array that could hold up to 100 sector numbers of free data sectors
  on the disk.  The entries currently in use are those stored in the range `0..s_nfree-1`.
* `s_ninode` - the number of "i-numbers" currently stored in the `s_inode[]` array.
* `s_inode[100]` - An array that could hold up to 100 "i-numbers" (indices of inodes).
  The entries currently in use are those stored in the range `0..s_ninode-1`.
* `s_flock`, `s_ilock`, `s_fmod`, `s_ronly` - These fields were used while the system
   was running and will not be of interest to us here.
* `s_time[2]` - The time the filesystem was last "mounted".

From this information, you can see that the number of sectors of inodes
(`s_isize`) is 80 and the total number of disk sectors in the filesystem
(`s_fsize`) is 4000 (07640 octal).  The data area of the disk starts immediately after
the inode area (*i.e.* in sector 82) and continues through sector 3999.
The remaining 872 sectors (4000-4871) were used for swapping.

The `s_time` field holds a representation of the date and time
that the filesystem was last mounted.  This is a 32-bit quantity
stored with the most-significant 16 bits in `s_time[0]` and
the least-significant 16 bits in `s_time[1]`.
The values stored on the disk are octal 04720, 067041, or hexadecimal
09D0, 6E21, which corresponds to the 32-bit hexadecimal value 09D06E21
or 164654625 in decimal.  This value represents a number of
seconds since the "Unix epoch" of midnight, January 1, 1970
(in the GMT time zone).  The particular value 164654625 corresponds
to the date `Fri Mar 21 13:23:45 EDT 1975`.

The final `s_padding[96]` field is not part of the original structure definition.
I have added it here to emphasize the fact that the other fields occupy less than a
full 512-byte sector and there are 96 bytes of unused space after them.

## Inodes

Inodes are the central object in the Unix filesystem.  Each inode contains all the
metadata about a single file (including also directories and other "special files"),
except for the file name.  In order to access a file on the disk it is first necessary
to obtain its inode.  Inodes "live" in a reserved section of the disk that starts
immediately after the super block.  Inodes are smaller than a single disk sector,
so multiple inodes are stored in each inode sector.  The entire inode area of the disk
essentially constitutes an array of inodes.  The index of an inode in this array is
called its "i-number".  The numbering scheme is 1-based, rather than the 0-based scheme
usually used for arrays, so inode number 1 occurs as the first inode in the first
disk sector immediately following the super block (*i.e.* sector 2).

The inodes start in sector 2 immediately following the super block.
The initial portion of the inode section appears as follows:

```
0002000 140755 001411 000001 000240 006745 000000 000000 000000
0002020 000000 000000 000000 000000 004720 070417 004615 063702
0002040 140755 001402 000001 001660 000421 000652 000000 000000
0002060 000000 000000 000000 000000 004720 067071 004471 021621
0002100 100755 001401 000001 002752 000122 000123 000124 000000
0002120 000000 000000 000000 000000 004720 065323 004471 021621
```

The C structure defining the format of an inode is the following
(edited from `/usr/sys/inode.h` on the disk image):

```c
struct inode {
        //char    i_flag;
        //char    i_count;
        //int     i_dev;
        //int     i_number;
        int     i_mode;
        char    i_nlink;
        char    i_uid;
        char    i_gid;
        char    i_size0;
        char    *i_size1;
        int     i_addr[8];
        //int     i_lastr;
	int     i_atime[2];     // Added for clarity
	int     i_mtime[2];     // Added for clarity
} inode[NINODE];
```

The `i_flag`, `i_count`, `i_dev`,
`i_number`, and `i_lastr` fields were only used
in the in-memory copy of an inode while the system was running,
and they were not stored on the disk.  I have commented them
in order to emphasize this.
In addition, the referenced structure definition does not reflect the
fact that the last 8 bytes of the inode were used to store a
"last access" time and a "last modification" time.
I have added fields `int i_atime[2]` and `int i_mtime[2]` to emphasize this.	
The total size of an inode can therefore be seen to be 32 bytes.
Since each disk sector is 512 bytes, this means that 512/32 = 16 inodes
are stored in each sector in the inode area of the disk.

Inode number 1, which appears at the beginning of the first inode block,
is a well-known inode for the root directory of the filesystem.
You can see from the octal dump above that the `i_mode` field for the
root directory is `0140755` in octal.  The bits of the
`i_mode` field constitute a bitmap of flags whose meanings are defined in
`/usr/sys/inode.h` as follows:

```c
/* modes */
#define IALLOC  0100000
#define IFMT    060000
#define         IFDIR   040000
#define         IFCHR   020000
#define         IFBLK   060000
#define ILARG   010000
#define ISUID   04000
#define ISGID   02000
#define ISVTX   01000
#define IREAD   0400
#define IWRITE  0200
#define IEXEC   0100
```

The flags value `0140000` found in inode number 1 corresponds to
`IALLOC | IFDIR`, which means that this inode is allocated and is the inode of a
directory.  (The `IFMT` constant defines a mask that is intended to be used
to extract these two bits from the rest of `i_mode`.)
If the `ILARG` flag (010000) is set,
it indicates that the inode is that of a "large" file, otherwise
it is a "small" file.
The scheme used to locate the file data on the disk is a bit different between
large files and small files, as will be discussed below.
The `ISUID` and `ISGID` bits are for privileged "set user ID" and "set group ID"
modes used for executables (you may research this yourself if you wish).
The `ISVTX` bit is also referred to as the "sticky bit".  It has had multiple
meanings in various systems over the years and I won't discuss it further.
The `IREAD`, `IWRITE`, and `IEXEC` bits are the basis for the familiar `rwx`
printout produced by `ls -l`.  The particular values shown correspond to read,
write, and execute permission by the file owner.  A similar scheme is used
to record permissions for the "owner's group" in the bit field masked by `070`,
and for all other users in the bit field masked by `07`, so there are nine
bits used for permissions in total.

The `i_nlink` field in an inode is the "link count", which records the number of
directory entries (*i.e.* links) refer to that inode.
The `i_uid` and `i_gid` fields give the numeric user ID and group ID, respectively
of the owner of the inode.
The `i_size0` and `i_size1` fields are used to specify a 24-bit file size.
The most-significant byte of the size is given by the `i_size0` field
and two least-significant two bytes are given by the `i_size1` field
(in this ancient C dialect, the type `char *` was sometimes used to represent
unsigned 16-bit integer values).
For inode number 1 in this disk image, the `i_size0` field is `0` and
the `i_size1` field is 000240 octal, which corresponds to a size of 160 bytes
for the root directory.

The `i_addr[8]` field of an inode contains up to 8 disk sector numbers,
which are used to obtain the actual file data.  The precise meaning of these sector
numbers depends on whether the file is a "large" file (`ILARG` is set) or a
"small" file (`ILARG` is not set).  This is discussed further below.

## Data blocks

Once the inode for a file has been obtained, the actual file data is retrieved
by using the file size in conjunction with the disk sector numbers in the
`i_addr` array.  For small files, the sector numbers in the `i_addr` array are
the numbers of sectors that contain actual file data.  The sector number in
`i_addr[0]` identifies the disk sector that contains the first 512 bytes of the file,
the sector number in `i_addr[1]` identifies the disk sector that contains the
next 512 bytes of the file, and so on.
For large files, the sector numbers in the `i_addr` array are not those of actual
data sectors, but rather they are the sector numbers of "indirect blocks", which
themselves contain sector numbers.  Each 512-byte indirect block can contain up
to 256 16-bit sector numbers, each of which is the number of a sector containing
file data.  So, for example, for a large file `i_addr[0]` would be the sector
number of an indirect block that contains the sector numbers of the first 256
data sectors of the file, `i_addr[1]` would be the sector number of an
indirect block that contains the sector numbers of the next 256 data sectors,
and so on.

## Directories

Directories are stored as files having a special format.
An inode representing a director will have the `IFMT` bits in the `i_mode`
field set to `IFDIR`.
Directories are otherwise stored the same as regular files (they can be small
or large, *etc.*).
The content of a directory is interpreted as a fixed-format table, each of
whose entries is 16 bytes long.  The first two bytes specify an inode number
(if this is 0 then the entry is unused) and the remaining 14 bytes specify
a file name (short names are null padded to 14 bytes and a 14-byte name will
not have any terminating null byte).

Every directory is required to have two special entries, named `.` and `..`.
The i-number associated with the entry `.` is the i-number of the directory itself,
and the i-number associated with entry `..` is the i-number of its parent
directory.  The directories form a tree, so that each directory other than
the root has a unique parent.  The `..` entry for the root directory contains
the i-number 1 of the root directory itself.

## "Special Files"

The file system was used to support a scheme for naming other file-like objects
called "special files".
Typically these would be interfaces to device drivers in the system kernel.
There were two types: "block-structured" special files, which represented things
like disk drives, and "character-structured" special files, which represented
things like terminals.  Block-structured special files were identified by the
`IFMT` bits in the inode `i_mode` field being set to `IFBLK`, and character-structured
special files had these bits set to `IFCHR`.
Special files did not have any actual data content stored on the disk.
Instead, `i_addr[0]` was used to store a "device number", which typically identified
a device driver in the system kernel.  The device number had two parts:
the "major" device number (in the most-significant byte), which typically identified
the driver for a particular kind of device, and the "minor" device number
(in the least-significant byte), which typically specified a unit number
(*i.e.* a particular instance of that kind of device).
Special files are typically mostly found in the directory `/dev`, though they
are permitted to occur anywhere.

## Pathnames

Pathnames are how users name objects in the filesystem.
In the Unix filesystem, they are not stored explicitly, but instead are interpreted by traversing
the directory hierarchy.  Traversal starting from the well-known root directory (i-number 1) is used
for "absolute" pathnames, which start with `/`, and traversal from the "current working
directory" (which depends on program execution context) is used for "relative" pathnames,
which do not start with `/`.
The process of taking a pathname and mapping it to an i-number by traversing the directory
hierarchy is called pathname "resolution".
In brief, pathname resolution proceeds by starting at a particular directory (the root directory,
for an absolute pathname) and examining the pathname components in succession.
For each pathname component, the current directory is searched for an allocated entry containing
the that component.  The i-number of that entry is then obtained.  If there are no more
pathname components, then that i-number is the final result of the pathname resolution.
If there are additional pathname components, then the i-number must be that of a directory,
which then becomes the directory to be searched for the next pathname component.
The traditional name of the Unix kernel function for performing pathname resolution is `namei`.
(For your amusement, the file `/usr/sys/ken/nami.c` contains the code for this function in the
Unix version 5 kernel.  Notable is how terse the code is.)

## Free Lists

A filesystem needs to have a mechanism for keeping track of what parts of the disk are in use
and what parts are free.  In the Unix filesystem, there are two types of things to keep
track of: inodes and data sectors.  On the disk a free inode can be distinguished from an
allocated inode by the fact that the `IALLOC` bit is clear in the `i_mode` field,
whereas for an allocated inode it is set.  So the set of free inodes can be determined
simply by scanning the inode area of the disk and looking at the `i_mode` field of each inode.
The `s_inode` array in the super block contains the i-numbers of up to 100 inodes.
The system uses this array as a quick way to find a free inode when it is needed; *e.g.*
to create a new file.  When the i-numbers in the `s_inode` array were used up, the kernel
would re-scan the inode area looking for unallocated inodes to use to "recharge" the array.
In a properly initialized filesystem, every i-number in the `s_inode` array should refer to an
actually unallocated inode.
However, this consistency property can be invalidated by a system crash at an inopportune time.
This is one reason why consistency checks have to be performed on the filesystem every time
the system is rebooted.

It is not as easy to to identify free data sectors as it is to identify free inodes.
Ultimately, a data sector is allocated if it is referenced either directly or indirectly from
the `i_addr` array of some allocated inode.  The set of allocated sectors can therefore be
determined by scanning all the inodes and finding all data sectors that are referenced by
some allocated inode.  The free data sectors will then be all those that are not allocated.
However, the system kernel needs a more efficient scheme to obtain free sectors when needed,
so an additional mechanism is used to keep track of them.  The Unix v5 filesystem uses for
this purpose a *free list* that is stored within the free sectors themselves.
The head of the free list consists of up to 100 sector numbers of free sectors in the
data area of the disk.  These are stored in the `s_free` array in the super block.
In a consistent filesystem, none of the sectors mentioned in `s_free` should actually
be allocated (*i.e.* referenced by some allocated inode).  The first sector number,
in `s_free[0]`, is the sector number of a disk sector that contains up to 100 additional
sector numbers of free sectors.  The first entry in that sector can in turn be the
sector number of a disk sector that contains up to 100 more sector numbers, and so on.
The kernel allocates sectors from `s_free[0]` in LIFO fashion, so that the sector in
`s_free[0]` is used last.  Before it is used, though, its contents are read and used to
recharge the `s_free` array in the super block.  If the contents of this sector are
entirely zero, then all the disk free sectors have been consumed.
(If you are interested, the file `/usr/sys/ken/alloc.c` contains the code for the functions
in the Unix version 5 kernel that allocate data blocks and inodes.)

## Canonical Pathnames

For various reasons, any given object in the Unix filesystem might have more than one
possible pathname.  One reason for this is the presence of `.` and `..` entries in
directories: any given pathname can be "padded" to a longer one by inserting unnecessary
`.` and `..` components.  Also, traditionally pathnames are allowed to contain
multiple `/` path separators in succession, with any such sequence being treated as
if it were a single `/`.
For the purposes of this assignment, we will define a pathname to be "canonical"
if it satisfies the following:

* No unnecessary `.` or `..` pathname components.
* No occurrences of successive `/` characters.
* Ends in `/` if and only if the path names a directory.

Note that for an absolute pathname (one that starts with `/`), no `.` or `..` components
are ever necessary.  For a relative pathname, some `.` or `..` components may be necessary,
depending on where the file being named "lives" relative to the starting directory
(you should think about this).
A directory can have at most one absolute pathname that is canonical, so for directories
the term "canonical path" is true to the usual meaning of "canonical" as "unique".
Objects other than directories can still have multiple pathnames, due to the fact that
they may be referenced by more than one directory entry, so the term "canonical path"
is somewhat of a misnomer in this case.
Nevertheless, we will use the definition above as our working definition.

# Part 3: Testing

Unit testing is a part of the development process in which small testable
sections of a program (units) are tested individually to ensure that they are
all functioning properly. This is a very common practice in industry and is
often a requested skill by companies hiring graduates.

> :nerd: Some developers consider testing to be so important that they use a
> work flow called test driven development. In TDD, requirements are turned into
> failing unit tests. The goal is then to write code to make these tests pass.

This semester, we will be using a C unit testing framework called
[Criterion](https://github.com/Snaipe/Criterion), which will give you some
exposure to unit testing. We have provided a basic set of test cases for this
assignment, however due to the fact that the specifications for this assignment
include only functional specifications for the whole program and not any
specifications for internal functions, the provided tests are actually "black box"
tests that test only externally observable functionality of the program,
rather than true unit tests, which would test the correct operation of
internal functions.  Criterion is really designed for unit tests, not black-box
tests, but it is still convenient as a test driver for black box tests.

The provided tests are in the `tests/basecode_tests.c` file.
The code in `tests/test_common.h` and `tests/test_common.c` provides some
infrastructure for running your program using `system()`, checking the exit
status of the program and capturing the standard output and standard error output
from the runs.

## Compiling and Running Tests

When you compile your program with `make`, a `dosiero_tests` executable will be
created in your `bin` directory alongside the normal `dosiero` executable. Running this
executable from the `hw1` directory with the command `bin/dosiero_tests` will run
the tests described above and print the test outputs to `stdout`. To obtain
more information about each test run, you can use the verbose print option:
`bin/dosiero_tests --verbose=0`.

The tests we have provided are very minimal and are meant as a starting point
for you to learn about Criterion, not to fully test your homework. You may write
your own additional tests in `tests/basecode_tests.c`. However, this is not required
for this assignment. Criterion documentation for writing your own tests can be
found [here](http://criterion.readthedocs.io/en/master/).

# Hand-in instructions
**TEST YOUR PROGRAM VIGOROUSLY!**

Make sure that you have adhered to any restrictions
(*e.g.* no functions other than `main()` in `main.c`)
set out in this assignment document.

Make sure your directory tree looks basically like it did when you started
(there could possibly be additional files that you added, but the original organization
should be maintained) and that your homework compiles (you should be sure to try compiling
with both `make clean all` and `make clean debug` because there are certain errors that can
occur one way but not the other).

This homework's tag is: `hw1`

`$ git submit hw1`

> :nerd: When writing your program try to comment as much as possible. Try to
> stay consistent with your formatting. It is much easier for your TA and the
> professor to help you if we can figure out what your code does quickly!
