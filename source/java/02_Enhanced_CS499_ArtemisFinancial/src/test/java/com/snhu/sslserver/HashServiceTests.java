package com.snhu.sslserver;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

/** Tests the core hashing rules without starting the web server. */
class HashServiceTests {

    private HashService service;

    @BeforeEach
    void setup() {
        service = new HashService();
    }

    @Test
    void knownSha256ValueMatchesStandardTestVector() {
        assertEquals(
                "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                service.sha256("abc"));
    }

    @Test
    void uppercaseExpectedChecksumIsAccepted() {
        String expected = service.sha256("abc").toUpperCase();
        HashResponse result = service.createResult("abc", expected);
        assertTrue(result.matchesExpected());
        assertEquals("SHA-256", result.algorithm());
    }

    @Test
    void wrongExpectedChecksumReportsMismatch() {
        HashResponse result = service.createResult("abc", "0".repeat(64));
        assertFalse(result.matchesExpected());
    }

    @Test
    void missingExpectedChecksumLeavesComparisonUnset() {
        HashResponse result = service.createResult("abc", null);
        assertNull(result.matchesExpected());
    }

    @Test
    void rejectsBlankInput() {
        assertThrows(InvalidHashInputException.class, () -> service.createResult("  ", null));
    }

    @Test
    void rejectsMissingInput() {
        assertThrows(InvalidHashInputException.class, () -> service.createResult(null, null));
    }

    @Test
    void rejectsOversizedInput() {
        assertThrows(InvalidHashInputException.class, () -> service.createResult("a".repeat(1025), null));
    }

    @Test
    void acceptsMaximumSize() {
        assertEquals(64, service.createResult("a".repeat(1024), null).checksum().length());
    }

    @Test
    void rejectsInvalidExpectedHash() {
        assertThrows(InvalidHashInputException.class, () -> service.createResult("abc", "not-a-hash"));
        assertThrows(InvalidHashInputException.class, () -> service.createResult("abc", "g".repeat(64)));
        assertThrows(InvalidHashInputException.class, () -> service.createResult("abc", ""));
    }

    @Test
    void preservesMeaningfulWhitespaceForHashing() {
        assertFalse(service.sha256("abc").equals(service.sha256("abc ")));
    }
}
