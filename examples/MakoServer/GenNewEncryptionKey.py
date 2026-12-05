# This script generates a secret key for the TPM using the operating system RNG.
# Refer to the documentation for detailed usage and security considerations.
#  https://realtimelogic.com/ba/examples/MakoServer/readme.html#TPM
#
# The generated key is stored in src/NewEncryptionKey.h. Existing files are
# preserved, including when this script is run directly. Requires Python 3.6+.
#
# To use the generated key in your project, compile with the flag:
#  -DMAKO_SOFTTPM_KEY_HEADER=\"NewEncryptionKey.h\"

import os

# Determine the script's directory and the target path in 'src'
scriptDir = os.path.dirname(os.path.abspath(__file__))
outputDir = os.path.join(scriptDir, "src")
headerFile = os.path.join(outputDir, "NewEncryptionKey.h")

keyLength = 512  # 512-byte encryption key

def generateRandomKey(length):
    return os.urandom(length)

def formatKeyArray(key):
    formatted = ",\n    ".join(", ".join(f"0x{byte:02x}" for byte in key[i:i+10]) for i in range(0, len(key), 10))
    return f"static const U8 ENCRYPTIONKEY[] = {{\n    {formatted}\n}};"

def generateHeaderFile():
    if os.path.lexists(headerFile):
        print(f"{headerFile} already exists; preserved.")
        return

    # Obtain all random bytes before creating a file. RNG failures must stop
    # generation, without falling back to a non-cryptographic generator.
    key = generateRandomKey(keyLength)
    content = f"""/* TPM main secret key embedded in the binary.
   Preserve this file across rebuilds and updates. Replacing this secret
   changes the derived keys. The key length must be greater than 255 bytes.
*/

{formatKeyArray(key)}
"""
    try:
        # Exclusive creation also preserves a file created after the check above.
        with open(headerFile, "x", encoding="ascii", newline="\n") as f:
            f.write(content)
    except FileExistsError:
        print(f"{headerFile} already exists; preserved.")
        return
    print(f"{headerFile} generated successfully.")

if __name__ == "__main__":
    generateHeaderFile()
