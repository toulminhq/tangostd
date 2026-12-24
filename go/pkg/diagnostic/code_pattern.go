package diagnostic

import "regexp"

// codePattern is the shape of every diagnostic code. A single-SSOT code
// is the two letters of the SSOT, the kind letter (P parse, V validate, L
// lint, C CLI), a hyphen and a three-digit number, e.g. FTP-001, MFV-012,
// CSL-001, YGC-001. C marks how the yongl command line was called, not a
// problem in a specs file, and only YG takes it (YGC is the yongl command
// line's own code). The TANGDOWN engine's own codes (TGP-001, TGV-030,
// TGL-005 …) have the general shape. A cross code, a rule between two
// SSOTs, is the two SSOTs' letters joined (four letters), the kind letter
// V or L (cross checks do not parse), a hyphen and a three-digit number,
// e.g. FTOAV-001, CSSTL-002. Group 1, 2 or 3 holds the kind letter.
var codePattern = regexp.MustCompile(`^(?:[A-Z]{2}([PVL])-[0-9]{3}|YG(C)-[0-9]{3}|[A-Z]{4}([VL])-[0-9]{3})$`)

// codeShapes names the shapes of codePattern in error messages.
const codeShapes = "<SSOT two letters><P|V|L|C>-<three digits> or <two SSOTs' four letters><V|L>-<three digits>"
