package com.snhu.sslserver;

import org.springframework.http.CacheControl;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

/**
 * Receives requests to generate or check a SHA-256 checksum.
 * The controller returns JSON instead of inserting user input into an HTML page.
 */
@RestController
public class HashController {

    private final HashService hashService;

    public HashController(HashService hashService) {
        this.hashService = hashService;
    }

    /**
     * Example: GET /hash?input=abc&expected=ba7816... (expected is optional).
     * This demonstration endpoint is for nonsensitive text; GET query parameters
     * may appear in browser history and web-server logs.
     */
    @GetMapping(value = "/hash", produces = MediaType.APPLICATION_JSON_VALUE)
    public ResponseEntity<HashResponse> getHash(
            @RequestParam("input") String input,
            @RequestParam(value = "expected", required = false) String expected) {

        HashResponse result = hashService.createResult(input, expected);
        return ResponseEntity.ok()
                .cacheControl(CacheControl.noStore())
                .header("X-Content-Type-Options", "nosniff")
                .body(result);
    }
}
