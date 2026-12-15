package com.snhu.sslserver;

import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

import org.springframework.boot.SpringApplication;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

@SpringBootApplication
@RestController
public class SslServerApplication {

	public static void main(String[] args) {
		SpringApplication.run(SslServerApplication.class, args);
	}

	// Endpoint with dynamic input (BEST for assignment)
	@GetMapping("/hash")
	public String getHash(@RequestParam(value = "input", defaultValue = "Dibbesh Banjade - CS 305 Project Two - 2026") String data) {
		return "<html><body><h1>Secure Hash Generator</h1>"
				+ "<p><strong>Data:</strong> " + data + "</p>"
				+ "<p><strong>SHA-256 Checksum:</strong> " + checksum(data) + "</p>"
				+ "</body></html>";
	}

	// SHA-256 checksum method
	private String checksum(String data) {
		try {
			MessageDigest digest = MessageDigest.getInstance("SHA-256");
			byte[] encodedHash = digest.digest(data.getBytes(StandardCharsets.UTF_8));
			StringBuilder hexString = new StringBuilder();

			for (byte b : encodedHash) {
				String hex = Integer.toHexString(0xff & b);
				if (hex.length() == 1) {
					hexString.append('0');
				}
				hexString.append(hex);
			}

			return hexString.toString();
		} catch (NoSuchAlgorithmException e) {
			throw new RuntimeException("Error generating checksum", e);
		}
	}
}