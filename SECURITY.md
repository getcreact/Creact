# Security policy

## Reporting a vulnerability

Please do not open a public issue for a security problem. Report it privately
through GitHub's [private vulnerability reporting](https://github.com/getcreact/Creact/security/advisories/new),
or by email to `ogathedev@gmail.com`.

Include what you found, the commit it applies to, and a way to reproduce it. You
will get an answer within a week.

## Scope

creact runs a JavaScript bundle inside the host process with the permissions of
that process. The bundle is trusted input, built by the application that ships
it, and creact does not sandbox it. Reports about what a malicious bundle can do are
out of scope, unless it escapes what the host explicitly exposed over the
bridge.

Everything else in the runtime is in scope:

- parsing of styles, fonts and images
- parsing of the command ring
- the C/C++ API

## Supported versions

Only the latest commit on the default branch is supported. There are no maintained
release branches.
