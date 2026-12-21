static constexpr struct {
    creact::PrimitiveType type;
    const char *name;
} kPrimitiveTags[] = {
    {creact::PrimitiveType::Box, "box"},
    {creact::PrimitiveType::Text, "text"},
    {creact::PrimitiveType::Image, "image"},
    {creact::PrimitiveType::NineSlice, "nineslice"},
    {creact::PrimitiveType::Sprite, "sprite"},
    {creact::PrimitiveType::TextInput, "textinput"},
    {creact::PrimitiveType::Svg, "svg"},
};
