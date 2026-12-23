# Graphviz Security Policy

If you think you have found a security issue in Graphviz, please first consider
the following:

1. Supplying untrusted input to Graphviz is not a supported use case. If you
   take input from untrusted users and run it through Graphviz, this is
   equivalent to allowing those users to run arbitrary code as you.
2. Graphviz should never be part of a security boundary. If you have built a
   system where Graphviz is on your critical security path, you need to rethink
   your system architecture.
3. Graphviz is maintained by volunteers who prioritize issues affecting human
   users, as opposed to artificial adversarial input.
4. Graphviz is more than 40 years old and written in memory unsafe languages.
   Users who wish to prioritize safety/security are encouraged to sandbox
   Graphviz instead of waiting in vain for memory safety to arrive.

This is not meant to discourage reporting issues. But rather to explain that
almost no Graphviz bugs are considered security issues. If you are a security
researcher, you may have more impact elsewhere.

## Reporting a Vulnerability

If you have read the above and still believe you have a genuine issue to report,
please file it using the procedure documented in README.md. If you file an issue
confidentially, you should assume it will be made public. The Graphviz
maintainers do not coordinate embargoes or provide detailed attribution.

If you file something you claim is a security issue but demonstrate by the
content of your message that you have not read this document, you will be banned
from the Graphviz project.
