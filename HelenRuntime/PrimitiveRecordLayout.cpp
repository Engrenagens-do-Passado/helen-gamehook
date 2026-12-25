#include <HelenHook/PrimitiveRecordLayout.h>
#include <stdexcept>

namespace helen {
PrimitiveRecordLayout::PrimitiveRecordLayout(std::size_t recordSize, std::size_t tagOffset, std::size_t tagWidth,
    std::size_t numberOffset, std::uint32_t numberTag, std::uint32_t undefinedTag)
    : RecordSize(recordSize), TagOffset(tagOffset), TagWidth(tagWidth), NumberOffset(numberOffset),
      NumberTag(numberTag), UndefinedTag(undefinedTag) {
    if ((TagWidth != 1 && TagWidth != 2 && TagWidth != 4) || RecordSize > 256 ||
        TagOffset > RecordSize || TagWidth > RecordSize - TagOffset ||
        NumberOffset > RecordSize || sizeof(double) > RecordSize - NumberOffset) {
        throw std::invalid_argument("Numeric record layout has invalid field extents");
    }
    if (!(TagOffset + TagWidth <= NumberOffset || NumberOffset + sizeof(double) <= TagOffset) || NumberTag == UndefinedTag) {
        throw std::invalid_argument("Numeric record layout overlaps fields or aliases primitive tags");
    }
    if (TagWidth < 4 && (NumberTag >= (1u << (TagWidth * 8)) || UndefinedTag >= (1u << (TagWidth * 8)))) {
        throw std::invalid_argument("Numeric record tag does not fit its declared width");
    }
}
}
