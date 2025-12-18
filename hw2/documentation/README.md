# Homework 2 Debugging, Fixing, and Optimizing - CSE 320 - Fall 2025
#### Professor Eugene Stark

### **Due Date: Friday 10/3/2025 @ 11:59pm**

# Introduction

In this assignment you are tasked with updating an old piece of
software, making sure it compiles and works properly in your VM
environment.  You will also attempt to improve its performance.

Maintaining old code is a chore and an often hated part of software
engineering. It is definitely one of the aspects which are seldom
discussed or thought about by aspiring computer science students.
However, it is prevalent throughout industry and a worthwhile skill to
learn.  Of course, this homework will not give you a remotely
realistic experience in maintaining legacy code or code left behind by
previous engineers but it still provides a small taste of what the
experience may be like.  You are to take on the role of an engineer
whose supervisor has asked you to correct all the errors in the
program, plus make it run faster.

By completing this homework you should become more familiar
with the C programming language and develop an understanding of:
- How to use tools such as `gdb` and `valgrind` for debugging C code
  and `gprof` for execution profiling.
- Modifying existing C code.
- Optimizing performance of C code.

## The Existing Program

Your goal will be to debug and try to optimize the `birp` program,
which is code submitted by a student for HW1 in a previous semester
of this course.  The `birp` program is a program designed to convert
image representations between the PGM ("Portable Gray Map") format and a
non-standard `birp` format that represents the pixel rasters using a
variant of a data structure called *binary decision diagrams* (BDDs).
The code you will work on is basically what the student submitted,
except for a few edits that I made to make the assignment more interesting
and educational :wink:.
You are free to make any changes you like to the code,
and it is not necessary for you to adhere to the restrictions involving
array brackets and the like, which were imposed on the original code.
(You should not, however, put any functions other than `main` in the
`main.c` file, as this will affect the Criterion test code.)
For this assignment, you may also make changes to the `Makefile`
(*e.g.* to change the options given to `gcc`).
If you find things that make the program very awkward to work on,
you are welcome to rewrite them, but it is not really in the sprit of
the assignment to just rewrite the whole thing (and I am guessing that
you probably don't want to do that anyway).  Instead, try to fix bugs
and make performance improvements within the context of the existing code.

Because you will need to have some understanding of what the program
is supposed to do, I have included
[the original assignment handout](README-birp.md).
You don't necessarily have to read this thoroughly to get started,
but you will need to refer to it at some point in order to
understand how to fix some of the bugs in the program and maybe to get
an idea of what kind of changes you can make to improve the performance
of the program while preserving its correctness.
It will probably require significant effort to understand the original
assignment and the particular implementation you have to work on, but to
have a realistic debugging and optimization experience it is necessary to
work on real code that has some depth to it.

### Getting Started - Obtain the Base Code

Fetch base code for `hw2` as you did for the previous assignments.
You can find it at this link:
[https://gitlab02.cs.stonybrook.edu/cse320/hw2](https://gitlab02.cs.stonybrook.edu/cse320/hw2).

Once again, to avoid a merge conflict with respect to the file `.gitlab-ci.yml`,
use the following command to merge the commits:


	    git merge -m "Merging HW2_CODE" HW2_CODE/master --strategy-option=theirs


Here is the structure of the base code:

<pre>
.
├── .gitlab-ci.yml
└── hw2
    ├── .gitignore
    ├── hw2.sublime-project
    ├── include
    │   ├── bdd.h
    │   ├── birp.h
    │   ├── const.h
    │   ├── debug.h
    │   ├── image.h
    │   └── studentheaders.h
    ├── Makefile
    ├── rsrc
    │   ├── checker.asc
    │   ├── checker.birp
    │   ├── checker.pgm
    │   ├── cour25.asc
    │   ├── cour25.birp
    │   ├── cour25.pgm
    │   ├── M.asc
    │   ├── M.birp
    │   ├── M.pgm
    │   ├── stone.asc
    │   ├── stone.birp
    │   └── stone.pgm
    ├── src
    │   ├── bdd.c
    │   ├── birp.c
    │   ├── image.c
    │   └── main.c
    ├── test_output
    │   └── .git-keep
    └── tests
        ├── bdd_unit_tests.c
        ├── blackBoxTests.c
        ├── rsrc
        │   ├── allBlack.asc
        │   ├── allBlack.birp
        │   ├── allBlack.pgm
        │   ├── AllWhite.asc
        │   ├── AllWhite.birp
        │   ├── AllWhite.pgm
        │   ├── BWHoriz.asc
        │   ├── BWHoriz.birp
        │   ├── BWHoriz.pgm
        │   ├── BWVert.asc
        │   ├── BWVert.birp
        │   ├── BWVert.pgm
        │   ├── cat.asc
        │   ├── cat.birp
        │   ├── cat.pgm
        │   ├── checker.asc
        │   ├── checker.birp
        │   ├── checker.pgm
        │   ├── cour25.asc
        │   ├── cour25.birp
        │   ├── cour25.pgm
        │   ├── M.asc
        │   ├── M_bdd_index_map.txt
        │   ├── M.birp
        │   ├── M.pgm
        │   ├── stone.asc
        │   ├── stone.birp
        │   ├── stone.pgm
        │   ├── test_allBlack.pgm
        │   ├── test_AllWhite.pgm
        │   ├── test_BWHoriz.pgm
        │   ├── test_BWVert.pgm
        │   ├── test_cat.pgm
        │   ├── test_checker.pgm
        │   ├── test_cour25.pgm
        │   ├── test_M.pgm
        │   ├── testStone.pgm
        │   └── wl.pgm
        ├── test_help
        │   ├── test_help.d
        │   ├── test_help.h
        │   └── test_help.o
        └── validargs_tests.c
</pre>

As usual, the `include` directory contains header files, the `src` directory contains
`.c` source files, and the `Makefile` tells the `make` utility how to build the program.
The `hw2.sublime-project` file is a configuration file for Sublime Text and the
`.gitlab-ci.yml` is a configuration file for the GitLab CI runners.  The `rsrc`
directory contains sample input and output files for the program, which were distributed
with the original basecode.
The `tests` directory contains the test code that was used in grading this assignment,
and the `tests/rsrc` directory contains some inputs used by the test code.
Some of the tests use helper functions that are provided only in binary form;
the binary is in the file `tests/test_help/test_help.o`.

Before you begin work on this assignment, you should read the rest of this document.
In addition, we additionally advise you to read the
[Debugging Document](DebuggingRef.md), in which the use of the `gdb` and `valgrind`
tools is discussed.

# Part 1: Debugging and Fixing

Complete the following steps:

1. Check that the code compiles 'out of the box' (it should).
   For this assignment, I have provided code that does not need any further
   tweaking to make it compile on our systems.

2. Fix bugs.  The program as distributed does not function correctly.
   You can use the Criterion test cases provided to show you the bugs.
   To get started, run `bin/birp_tests --verbose -j1`.
   Choose one of the test cases that fails and debug it until you understand
   how to fix it.  "Rinse and repeat" until all the test cases pass.
   You would be well advised to make use of `git` to keep track of what
   you have done to the program, in case you find out that you "fixed"
   something incorrectly and you need to backtrack.
   Also, note that a major purpose of the assignment is to motivate you to learn how
   to use the `gdb` and `valgrind` tools to improve your debugging efficiency,
   so definitely make a significant effort to do this.

> :nerd:  Although it ought to be possible to more or less straightforwardly debug code
> that is being run under Criterion, as a practical matter there are some issues
> with this, which make it very inconvenient (and risky) to do.  The instructions given on
> the [Criterion documentation website](http://criterion.readthedocs.io/en/master/debug.html)
> will work, however note that: (1) the `gdbserver` utility must be installed
> as the Criterion documentation states; (2) it is necessary to run the program to be tested
> using `sudo`, so that it runs with superuser privileges
> (e.g. `sudo bin/birp_tests --debug=gdb` in the context of the current assignment).
> If you don't use `sudo` in (2), then the program will hang, even though the `gdbserver`
> does in fact run and start listening on TCP port 1234.  The technical problem seems to be
> that the kernel denies the `ptrace()` system call Criterion does after starting `gdbserver`,
> so the server is never able to attach to the program to be debugged.
> This denial is a security feature that makes a lot of sense (I won't go into the details).
> In theory, though, it is supposed to be possible to disable it and run the program to
> be debugged with normal privileges by doing `sudo sysctl -w kernel.yama.ptrace_scope=0`;
> however, this does not seem to work, so it is either a kernel bug or there is some
> other unknown interlocking feature that also needs to be adjusted.
>
> As you can well imagine, it is not a particularly desirable thing to run a buggy program
> with superuser privileges, so I don't advise trying to debug this way, except perhaps
> if you are running on a "throwaway" VM that you have backed up in case of corruption.
> The workaround I recommend if you need to debug a Criterion test case, is to basically
> extract the test code and "transplant" it into `main()`.  You will have to comment out
> the Criterion assertions and such, which might make this difficult to do, but if you can do it
> then you can just use normal debugging on the non-Criterion version of the program.

   You will no doubt notice that some of the test cases fail due to exceeding the time
   limit allotted for them to complete.  While working on the code, you might find it useful
   to temporarily increase the time limit.  Time limits occur in two places:
   one is in the `.timeout` specifications in the Criterion test headers, and the other
   (for "black-box" tests) is in the `ulimit` specification in the shell command used
   by the test code to launch the program.  Both of these have typically been set to
   10 seconds.  If you find that increasing the time limits will allow the program to pass
   some of the tests that it previously timed out on, you might want to go on to the
   performance optimization part of the assignment, in case during that activity you might
   discover how to speed up the offending tests.  During grading, though, we will assess the
   correctness of your submission using the originally given timeouts, but we might choose to
   allow somewhat longer for our performance testing runs.

3. Use `valgrind` to identify any memory access errors.  Fix any errors you find.

Run `valgrind` using the following command:

	    valgrind bin/birp [ARGS TO BIRP]

>**Hint:** You will probably find it very useful to use valgrind to find some
>of the bugs in step 2, so you may want to try it out before getting too involved
>in step 2.

> :scream: You are **NOT** allowed to share or post on PIAZZA
> solutions to the bugs in this program, as this defeats the point of
> the assignment. You may provide small hints in the right direction,
> but nothing more.

# Part 2: Optimizing

For this part, your objective is to improve the execution speed of the program
as much as you can manage.  Some of the points assigned during grading will depend on
how much faster your version of the program works than the original version.
We will only be interested in the performance of your program in converting
PGM input to BIRP output without any additional transformations being applied,
so you need not focus your attention on the rotation, zoom, *etc.* transformations.
You should use the following strategy in trying to speed up the program:

1.  Use `gprof` to create an execution profile of the program.  The use of
	`gprof` has been discussed in class.  A separate target, `prof` has been
        included in the `Makefile` for building the program with profiling enabled.
        Using `make clean prof` will rebuild the entire program for profiling.

2.  Use techniques discussed in class and in the textbook to improve the
	execution speed of the program.  For example, one thing you should do
	is to use the execution profile to identify "hot spots" in the code
        that might benefit from optimization and try to rewrite the code so that
	the program runs faster.

3.  Use `git` to maintain a history of changes that you made and the
	`gprof` profiles of the associated program versions.  It is a good idea
	to do this because not everything you try is going to speed up the
	program and sometimes you will make it worse.
	It is not necessary for this experimental history to be part of what
	you submit.  I would suggest using a separate branch or branches for
	this purpose.  Once you have identified the changes that produce the
	most improvement, you can merge or cherry pick them back into the
	master branch before submitting your work.

>**Note:** You might find that the sample files provided with the assignment handout
> and test cases are too small to provide reliably repeatable results using a
> sampling-based profiler such as `gprof`.  In that case, you will need to test the
> program on substantially longer input files.  I have provided a few additional test
> files that I was successful in processing:
>
>    * [Jammy-Jellyfish](xtra_rsrc/Jammy-Jellyfish_WP_4096x2304_Grey.pgm)  (9MB)
>	      Should run quickly, but requires close to the maximum number of BDD nodes,
>             as originally configured.
>
> The following could only be processed after increasing `BDD_NODES_MAX` to `(1<<24)`
> and `BDD_HASH_SIZE` to `33554467`:
>
>    * [mars_PIA26552_zoom_and_pan](xtra_rsrc/mars_PIA26552_zoom_and_pan.pgm)  (8MB)
>      	      Takes a little bit longer to run, but still fairly quick.
>    * [Rocknest](xtra_rsrc/36566_PIA16453_sol64_from_Rocknest_WB.pgm)  (41MB)
>      	      A heavy test.  With appropriate fixes to the original program,
>	      you should be able to process this in less than 10 minutes (more or less),
>	      depending on the speed of your CPU.
>

> :scream: **Please do not commit any large test files to your repository!!!**

# Unit Testing

For this assignment, we have provided the set of Criterion tests that
were used to grade this program in the semester in which it was originally
assigned.  You will want to use these tests to help you identify and
correct bugs in the handout version of the program.  We encourage you
also to look at how these tests were constructed, so that you can use
similar ideas in later assignments to test your own code.
Many of tests are true "unit tests", which test individual
functions in the program.  Other tests are "black box tests", which
test the behavior of the program as a whole.  Although Criterion is designed
to a tool for unit testing, we have also used it to create black box tests
as well.  In unit testing, each test case directly calls functions of the
program under test.  In black box testing, each test case launches an
instance of the program as a separate process, after arranging to feed
it input and capture its output for analysis.
We use the Linux `system()` function to launch an instance of the program
for testing.

Criterion provides for test cases to be organized into *suites* of
related tests.  In the `tests` directory, the files
`validargs_tests.c`, `bdd_unit_tests.c`, and `blackBoxTests.c` contain tests.
Each test has one or more *assertions* that check whether the code is
functioning properly.  The failure of an assertion causes the unsuccessful
termination of a test.  Other failures during execution, such as a seg-fault,
will also cause the unsuccessful termination of the test.
A test succeeds if it runs to the end without any failures.

Tests are invoked by running: `bin/birp_tests`.  By default, Criterion
runs multiple tests in parallel (as separate processes) and only reports
on failures.  This is normally the desired behavior -- you run tests
to make sure that changes to the program have not caused tests that
previously passed to now fail, and you don't want to be distracted by
a lot of chit-chat.  On the other hand, when using the tests to try to
debug the program, it is probably useful to get somewhat more verbose
output.  This can be done using `bin/birp_tests --verbose`.
In addition, when tests are run in parallel, the results can appear
in different orders in different runs, leading to confusion.
You can cause the tests to be run sequentially by adding the `-j1`
option (run the tests as just one "job").  In some cases, the `-j1`
option may be essential if the tests were not written with suitable
attention paid to the possibility that they would run concurrently.
For example, if two different tests write output to the same output file,
then they will likely not work properly when run concurrently.

You may write more of your own tests if you wish.  Criterion documentation
for writing your own tests can be found
[here](http://criterion.readthedocs.io/en/master/).

Besides running Criterion unit tests, you should also test the final
program that you submit with `valgrind`, to verify that no memory
access errors are found.  The use of `valgrind` is discussed in the
[Debugging Document](DebuggingRef.md).
Note that the `birp` program does not use dynamic storage allocation,
so we won't need to take advantage of the ability of `valgrind` to
identify memory leaks for this assignment.  However, you will likely
want to know about this for future assignments.

# Performance Testing

To evaluate the performance of your submission, we will perform several runs
of your program, supplying test inputs with various characteristics.
Once again, for performance evaluation we will only be testing the program in
the basic mode of converting input supplied in PGM format to output in BIRP format.
In each case, it will be checked whether your program produces the correct output.
This is really prerequisite to performance testing, because otherwise it would be possible
to "optimize" a program by having it do nothing, which would of course be
very fast.  If your program produces the correct output, then the time taken
for the test runs will be averaged to produce some kind of stable statistical
profile of its performance.  We will then classify your program at a particular
level of performance improvement (as compared to the base code and the submissions
of other students) and will assign points on the basis of this classification.
Part of the testing protocol will be to validate the correctness of output produced.
If the program fails to produce correct output, or if the program crashes during a
test run, then the results of that run will be discarded and a normalized score
of 0 will be substituted.  So to get points for performance optimization it is
pretty important for you to make sure that your submission works reliably.

It is likely that we will use the following protocol to assign points, which
is what was used last semester and seemed to be reasonable:
First, each student submission was run five times on each of the test inputs
used to measure performance and the running time was averaged over the five runs
to obtain a raw score R for that test input for each student submission.
Next, the worst (largest) time taken by any student submission was identified,
and each student's raw score was normalized using the formula N = 1 - R/W,
where N is the normalized score, R is the raw score for that student,
and W was the worst time exhibited by any student submission.  The idea here
is to map the raw timing scores into the range [0, 1], so that the slowest
programs receive normalized scores near zero and the fastest programs receive
scores near 1.  Finally, the normalized score was multiplied by a number of
points chosen so as to weight this part of the assignment appropriately compared
to the other parts.  Last semester, we gave the performance optimization part
of the assignment a weight roughly equal to the debugging part of the assignment.


# Hand-in Instructions

Ensure that all files you expect to be on your remote
repository are pushed prior to submission.

This homework's tag is: `hw2`

	    $ git submit hw2

