package com.snhu.sslserver;

import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.HexFormat;
import java.util.Locale;
import java.util.regex.Pattern;

import org.springframework.stereotype.Service;

/**
 * Calculates SHA-256 checksums and checks input before processing it.
 * Keeping this code outside the controller makes it easier to test.
 */
@Service
public class HashService {

    static final int MAX_INPUT_CHARS = 1024;
    private static final Pattern SHA256_HEX = Pattern.compile("[0-9a-fA-F]{64}");

    /**
     * Build an integrity-check result. The expected checksum is optional. If
     * supplied, it must contain exactly 64 hexadecimal characters.
     * Comparison checks whether content matches the supplied hash; it does not
     * establish who originally created or approved the content.
     */
    public HashResponse createResult(String input, String expected) {
        if (input == null || input.isBlank()) {
            throw new InvalidHashInputException("Input must contain non-whitespace text.");
        }
        if (input.length() > MAX_INPUT_CHARS) {
            throw new InvalidHashInputException("Input must be 1024 characters or fewer.");
        }
        if (expected != null && !SHA256_HEX.matcher(expected).matches()) {
            throw new InvalidHashInputException("Expected checksum must be 64 hexadecimal characters.");
        }

        String checksum = sha256(input);
        Boolean matchesExpected = null;
        if (expected != null) {
            // Comparing the hexadecimal strings is sufficient here: a checksum is
            // not a secret authentication token. Normalize letter case only.
            matchesExpected = checksum.equals(expected.toLowerCase(Locale.ROOT));
        }
        return new HashResponse("SHA-256", input, checksum, matchesExpected);
    }

    /** Calculate a repeatable SHA-256 checksum using Java's standard implementation. */
    public String sha256(String input) {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] hash = digest.digest(input.getBytes(StandardCharsets.UTF_8));
            return HexFormat.of().formatHex(hash);
        } catch (NoSuchAlgorithmException exception) {
            throw new IllegalStateException("SHA-256 is unavailable on this Java runtime.", exception);
        }
    }
}
