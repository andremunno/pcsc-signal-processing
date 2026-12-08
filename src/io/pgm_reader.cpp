/// @file
/// @brief Implementation of PgmReader and ReadPgmMaxValue: parses the header
/// and the ASCII (P2) or binary (P5) pixels of a PGM file

#include "io/pgm_reader.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "data/image.h"

namespace signal_processing {

namespace {

// Helper function used to skip whitespaces and comments in the pgm file
void SkipWhitespaceAndComments(std::istream& read_file) {
  while (true) {
    // peek() reads the next char without consuming it
    if (std::isspace(read_file.peek()))
      // If the char is a space (space, tab, \n, \r, ...) it is consumed
      read_file.get();
    else if (read_file.peek() == '#')
      // If there is a # for a comment, we ignore the whole comment
      read_file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    else
      return;
  }
}

// Fields of the PGM header
struct PgmHeader {
  std::string format;  // "P2" (ASCII) or "P5" (binary)
  int width = 0;       // Number of columns
  int height = 0;      // Number of rows
  int max_value = 0;   // Value of white
};

// Reads and validates the PGM header (format, width, height, max value)
PgmHeader ReadHeader(std::istream& read_file) {
  PgmHeader header;
  read_file >> header.format;
  // P2 and P5 are the two possible encoding ways of a PGM file
  if (header.format != "P2" && header.format != "P5")
    throw std::runtime_error("Invalid PGM format");
  SkipWhitespaceAndComments(read_file);
  read_file >> header.width;
  if (read_file.fail()) throw std::runtime_error("Invalid PGM width");
  SkipWhitespaceAndComments(read_file);
  read_file >> header.height;
  if (read_file.fail()) throw std::runtime_error("Invalid PGM height");
  SkipWhitespaceAndComments(read_file);
  read_file >> header.max_value;
  if (read_file.fail()) throw std::runtime_error("Invalid PGM max val");
  // Consume the single whitespace between max value and the pixels
  read_file.get();
  if (header.width < 1) throw std::runtime_error("Invalid width");
  if (header.height < 1) throw std::runtime_error("Invalid height");
  if (header.max_value < 1 || header.max_value > 65535)
    throw std::runtime_error("Invalid max val");
  return header;
}

// Reads the ASCII (P2) pixels and divides them by max value, so that they
// are in [0, 1]
template <std::floating_point T>
void ReadAsciiPixels(std::istream& read_file, const PgmHeader& header,
                     std::span<T> pixels) {
  for (T& pixel : pixels) {
    int value = 0;
    read_file >> value;
    if (read_file.fail()) throw std::runtime_error("Invalid PGM entrance");
    if (value < 0 || value > header.max_value)
      throw std::runtime_error("PGM pixel value out of range");
    pixel = static_cast<T>(value) / header.max_value;
  }
}

// Reads the binary (P5) pixels and divides them by max value, so that they
// are in [0, 1]
template <std::floating_point T>
void ReadBinaryPixels(std::istream& read_file, const PgmHeader& header,
                      std::span<T> pixels) {
  int bytes_per_pixel = 1;
  if (header.max_value > 255) bytes_per_pixel = 2;
  std::vector<unsigned char> buffer(pixels.size() * bytes_per_pixel);
  read_file.read(reinterpret_cast<char*>(buffer.data()),
                 static_cast<std::streamsize>(buffer.size()));
  if (read_file.gcount() != static_cast<std::streamsize>(buffer.size())) {
    throw std::runtime_error("PGM file is truncated");
  }
  for (std::size_t k = 0; k < pixels.size(); ++k) {
    int value = 0;
    if (bytes_per_pixel == 1) {
      value = buffer[k];
    } else {
      // 2-byte samples: most significant byte first (PGM spec)
      value = (buffer[2 * k] << 8) | buffer[2 * k + 1];
    }
    if (value > header.max_value) {
      throw std::runtime_error("PGM pixel value out of range");
    }
    pixels[k] = static_cast<T>(value) / header.max_value;
  }
}

}  // namespace

int ReadPgmMaxValue(const std::filesystem::path& path) {
  std::ifstream read_file(path, std::ios::binary);
  if (!read_file.is_open())
    throw std::runtime_error("Could not open file: " + path.string());
  const PgmHeader header = ReadHeader(read_file);
  return header.max_value;
}

template <std::floating_point T>
Image<T> PgmReader<T>::Read(const std::filesystem::path& path) const {
  // Binary mode: P5 pixels are raw bytes and must not be altered by newline
  // translation; the >> reads used for P2 work in binary mode as well
  std::ifstream read_file(path, std::ios::binary);
  if (!read_file.is_open())
    throw std::runtime_error("Could not open file: " + path.string());

  const PgmHeader header = ReadHeader(read_file);
  // Creates a channel with height and width read from PGM header
  Data<T, 2> channel({static_cast<std::size_t>(header.height),
                           static_cast<std::size_t>(header.width)});

  if (header.format == "P2")
    // P2 is the ASCII encoding
    ReadAsciiPixels(read_file, header, channel.values());
  else
    // P5 is the binary encoding
    ReadBinaryPixels(read_file, header, channel.values());

  std::vector<Data<T, 2>> channels;

  // Move the pixels into the image: the buffer is not copied
  channels.push_back(std::move(channel));

  return Image<T>(std::move(channels));
}

// Explicit instantiation: the template code is generated here for float and
// double only
template class PgmReader<float>;
template class PgmReader<double>;
}  // namespace signal_processing
