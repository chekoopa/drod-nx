        // Numeric styles in this 2.0 database use the 2.x XML import mapping.
        if (this->style.empty()) {
            const int legacy = c4_IntProp("Style")(row);
            static const WCHAR* names[] = {L"", L"Foundation", L"Deep Spaces", L"Iceworks",
                L"Swamp", L"Forest", L"Caldera", L"City", L"Greenhouse", L"Fortress"};
            if (legacy >= 1 && legacy <= 9) this->style = names[legacy];
        }
