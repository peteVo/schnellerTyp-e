# Windows Text Services Framework feasibility

The portable Windows application uses a standard-user keyboard hook and tagged
replacement batches. Its focus and integrity checks narrow where it can make
edits. It cannot determine the input purpose of every custom control or hold a
transaction on an application's text store.

A separate native Windows target could adapt the existing C++20
`CompositionSession` to TSF. The adapter would activate in the selected text
service profile, scope preedit to the owning text context and request a write
edit session before changing a range. It would map the engine's code-point
caret position to the native UTF-16 range and end the composition on focus
changes. Application read-only state, input scope and edit-session failures
would be explicit bypass or cancellation cases. Host coverage would still
need testing with native Edit, rich text, Qt, browser and raw-input clients.
[Microsoft TSF interfaces](https://learn.microsoft.com/en-us/windows/win32/api/_tsf/)
[Edit sessions](https://learn.microsoft.com/en-us/windows/win32/api/msctf/nf-msctf-itfcontext-requesteditsession)

Distribution adds a COM in-process server, language-profile and category
registration, installation and clean removal, and an architecture matrix for
supported hosts. Microsoft requires third-party IMEs to be digitally signed
and to comply with TSF and Windows app rules. A native rollout would require
an approved signing identity, signed installation tests and an explicit
input-source migration. Portable hook settings and stable profile IDs could
be reused, with one active processor during each migration test.
[Text service registration](https://learn.microsoft.com/en-us/windows/win32/tsf/text-service-registration)
[Third-party IME requirements](https://learn.microsoft.com/en-us/globalization/input/input-method-editors)
[Windows IME design requirements](https://learn.microsoft.com/en-us/windows/apps/develop/input/input-method-editor-requirements)

The engineering scope includes the adapter, composition and focus tests,
registration and rollback, signed delivery, and testing in all supported
application classes. This campaign keeps the hook as its Windows delivery
target. The feasibility review did not install or register a service.
